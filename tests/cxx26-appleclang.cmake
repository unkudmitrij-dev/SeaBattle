# Audit-only workaround for CMake 3.31 not knowing Apple's C++26 flag.
# Use only after verifying that the selected Apple Clang accepts -std=c++2c.
# The normal application configuration remains untouched.
if(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
    set(CMAKE_CXX26_STANDARD_COMPILE_OPTION "-std=c++2c")
    set(CMAKE_CXX26_EXTENSION_COMPILE_OPTION "-std=gnu++2c")
endif()
