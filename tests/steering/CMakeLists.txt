cmake_minimum_required(VERSION 3.16)

project(steering_unit_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

enable_testing()

add_executable(test_steering_unit
    test_steering.c
    ../../src/steering.c
)

target_include_directories(test_steering_unit PRIVATE
    mocks
    ../../include
)

target_compile_options(test_steering_unit PRIVATE
    -Wall
    -Wextra
)

add_test(NAME steering_unit COMMAND test_steering_unit)
