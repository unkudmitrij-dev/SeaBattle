# Воспроизведение аудита SeaBattle

Из корня проекта:

```sh
python3 tests/run_audit.py
```

Скрипт ищет CMake в PATH, затем в комплекте CLion для Apple Silicon. Другой путь можно передать через `--cmake /absolute/path/to/cmake`. Нужны Python 3, CMake ≥ 3.31 и компилятор с режимом C++26. Внешние библиотеки не загружаются.

Выполняются три сборки: исходная конфигурация, принудительный режим C++26 и C++26 с AddressSanitizer + UndefinedBehaviorSanitizer. Каждая запускает CTest и штатный SeaBattle. Вывод, команды, коды возврата и JUnit XML сохраняются в `audit-evidence/`. На исходниках аудита ожидаются код 1 у скрипта и код 8 у CTest: регрессия `placement_after_shots` обнаруживает ошибку. Строгая конфигурация без обхода CMake также завершается ошибкой на зафиксированной связке инструментов. Эти ошибки не маскируются.

Для запуска только тестов в C++26:

```sh
CMAKE=/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin/cmake
CTEST=/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin/ctest
"$CMAKE" -S . -B build-audit-cxx26 \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_STANDARD_REQUIRED=ON \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DCMAKE_USER_MAKE_RULES_OVERRIDE=tests/cxx26-appleclang.cmake \
  '-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic'
"$CMAKE" --build build-audit-cxx26 -j 4
"$CTEST" --test-dir build-audit-cxx26 --output-on-failure
"$CTEST" --test-dir build-audit-cxx26 -V -R '^audit\.placement_after_shots$'
```

`cxx26-appleclang.cmake` задаёт флаг `-std=gnu++2c` для AppleClang, который CMake 3.31.6 самостоятельно не выбирает. Он действует только при явном указании и не меняет штатные настройки приложения. Применять его следует после успешной проверки `clang++ -std=c++2c -fsyntax-only GameTypes.cpp`. На других компиляторах файл ничего не переопределяет. Наличие режима C++26 не является проверкой полноты реализации всего стандарта.

Для отдельной сборки с санитайзерами:

```sh
"$CMAKE" -S . -B build-audit-sanitizers \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_STANDARD_REQUIRED=ON \
  -DCMAKE_USER_MAKE_RULES_OVERRIDE=tests/cxx26-appleclang.cmake \
  '-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all' \
  '-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined'
"$CMAKE" --build build-audit-sanitizers -j 4
ASAN_OPTIONS=halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
  "$CTEST" --test-dir build-audit-sanitizers -V
```

В CTest зарегистрированы 23 группы. У каждой таймаут 30 секунд. Код 77 означает SKIP: ручная расстановка отсутствует, а редкое исчерпание генератора не форсируется. Функции `CHECK` не отключаются в Release. Очереди тестовых игроков ограничены; запрос лишнего хода приводит к ошибке. У тестового бота лимит 100 запросов, проверяются уникальность, обратная связь и результат на отдельной копии поля.

Seed: флоты `0..999`, партии `10000..10099`, перебор целей `1701`, окружения кораблей `2000..2679`, независимость выбора от собственного поля `31415`. Воспроизводимость последовательности `rand()` относится к той же реализации стандартной библиотеки; между платформами конкретные партии могут различаться. Штатный `main` использует время и служит только дополнительной проверкой запуска.

Предлагаемые исправления находятся в `audit-evidence/proposed-fixes.patch`; к рабочим игровым исходникам они не применены. В отдельной копии патч вместе с явной настройкой C++26 прошёл 21 тест, 2 пропущены, включая запуск с ASan/UBSan. Подробности и ограничения — в `SeaBattle-audit-report.md`.
