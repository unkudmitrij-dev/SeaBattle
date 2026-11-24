#!/usr/bin/env python3
"""Reproduce the audit, retain output, and return nonzero for any failed test.

No dependency downloads. Expected failures are recorded, never marked PASS.
Run from any directory: python3 /path/to/SeaBattle/tests/run_audit.py
"""
import argparse
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--cmake', default=shutil.which('cmake') or '/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin/cmake')
args = parser.parse_args()
cmake = str(Path(args.cmake).resolve())
ctest = str(Path(cmake).with_name('ctest'))
evidence = ROOT / 'audit-evidence'
evidence.mkdir(exist_ok=True)
records = []


def run(name, command, timeout=120, env=None):
    print(f'Running {name}', flush=True)
    try:
        result = subprocess.run(command, cwd=ROOT, text=True, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, timeout=timeout, env=env)
        output, code = result.stdout, result.returncode
    except subprocess.TimeoutExpired as error:
        output = error.stdout or ''
        if isinstance(output, bytes):
            output = output.decode(errors='replace')
        output += '\nAUDIT TIMEOUT\n'
        code = 124
    (evidence / f'{name}.log').write_text('$ ' + shlex.join(command) + '\n' + output)
    records.append({'name': name, 'command': command, 'returncode': code})
    print(f'  exit={code}, log=audit-evidence/{name}.log', flush=True)
    return code


run('environment', ['uname', '-a'])
run('cmake-version', [cmake, '--version'])
run('compiler-version', ['clang++', '--version'])
run('cxx26-compiler-probe', ['clang++', '-std=c++2c', '-fsyntax-only', 'GameTypes.cpp'])
# Deliberately no workaround: records whether the native CMake configuration can enforce C++26.
strict_result = run('strict-original-configure', [cmake, '-S', '.', '-B', 'build-audit-strict', '-DCMAKE_CXX_STANDARD_REQUIRED=ON'])
failed = strict_result != 0
for name, folder, extra in [
    ('baseline', 'build-audit', []),
    ('cxx26', 'build-audit-cxx26', [
        '-DCMAKE_CXX_STANDARD_REQUIRED=ON', '-DCMAKE_USER_MAKE_RULES_OVERRIDE=tests/cxx26-appleclang.cmake',
        '-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic']),
    ('sanitizers', 'build-audit-sanitizers', [
        '-DCMAKE_CXX_STANDARD_REQUIRED=ON', '-DCMAKE_USER_MAKE_RULES_OVERRIDE=tests/cxx26-appleclang.cmake',
        '-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all',
        '-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined']),
]:
    configured = run(name + '-configure', [cmake, '-S', '.', '-B', folder,
                                         '-DCMAKE_BUILD_TYPE=Debug', '-DCMAKE_EXPORT_COMPILE_COMMANDS=ON', *extra])
    if configured or run(name + '-build', [cmake, '--build', folder, '--clean-first', '-j', '4']):
        failed = True
        continue
    shutil.copyfile(ROOT / folder / 'compile_commands.json', evidence / f'{name}-compile-commands.json')
    environment = os.environ.copy()
    if name == 'sanitizers':
        environment['ASAN_OPTIONS'] = 'halt_on_error=1'
        environment['UBSAN_OPTIONS'] = 'halt_on_error=1:print_stacktrace=1'
    code = run(name + '-ctest', [ctest, '--test-dir', folder, '-V', '--output-junit',
                                str(evidence / f'{name}-ctest.xml')], env=environment)
    failed = failed or code != 0
    smoke = run(name + '-main', [str(ROOT / folder / 'SeaBattle')], timeout=30, env=environment)
    failed = failed or smoke != 0
    # A zero exit alone isn't sufficient evidence of a completed game.
    smoke_log = (evidence / f'{name}-main.log').read_text()
    if 'Победил игрок ' not in smoke_log or 'Партия завершена.' not in smoke_log:
        failed = True
(evidence / 'commands.json').write_text(json.dumps(records, ensure_ascii=False, indent=2) + '\n')
print('Audit finished. See audit-evidence/; failures are retained as failing tests.')
raise SystemExit(1 if failed else 0)
