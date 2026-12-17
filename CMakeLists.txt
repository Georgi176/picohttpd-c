cmake_minimum_required(VERSION 3.16)
project(picohttpd_c C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(picohttpd_core STATIC
    src/http_parser.c
    src/router.c
    src/server.c
)
target_include_directories(picohttpd_core PUBLIC include)
target_compile_options(picohttpd_core PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(picohttpd src/main.c)
target_link_libraries(picohttpd PRIVATE picohttpd_core)
target_compile_options(picohttpd PRIVATE -Wall -Wextra -Wpedantic -Werror)

enable_testing()
add_executable(test_picohttpd tests/test_picohttpd.c)
target_link_libraries(test_picohttpd PRIVATE picohttpd_core)
target_compile_options(test_picohttpd PRIVATE -Wall -Wextra -Wpedantic -Werror)
add_test(NAME picohttpd_unit_tests COMMAND test_picohttpd)
