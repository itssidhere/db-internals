cmake_minimum_required(VERSION 3.20)
project(wal LANGUAGES CXX)

add_library(wal STATIC
    src/wal.cpp
    src/io_utils.cpp
    src/codec.cpp
)

target_include_directories(
    wal PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(wal PUBLIC cxx_std_20)
target_compile_options(wal PRIVATE -Wall -Wextra -Werror)

enable_testing()

add_executable(wal_smoke
    tests/smoke_test.cpp
)
target_link_libraries(wal_smoke PRIVATE wal)
target_compile_options(wal_smoke PRIVATE -Wall -Wextra -Werror)

add_test(NAME wal_smoke COMMAND wal_smoke)