cmake_minimum_required(VERSION 3.16)


set(MCU atmega328p)
set(F_CPU 16000000UL)

project(hovercraft_firmware C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

enable_testing()

set(STEERING_UNIT_TEST_BUILD_DIR "${CMAKE_BINARY_DIR}/steering-unit-tests")
add_custom_target(steering_unit_tests
    COMMAND ${CMAKE_COMMAND}
        -S "${CMAKE_CURRENT_SOURCE_DIR}/tests/steering"
        -B "${STEERING_UNIT_TEST_BUILD_DIR}"
        -DCMAKE_TOOLCHAIN_FILE=
    COMMAND ${CMAKE_COMMAND} --build "${STEERING_UNIT_TEST_BUILD_DIR}"
    COMMAND ${CMAKE_COMMAND} -E chdir
        "${STEERING_UNIT_TEST_BUILD_DIR}"
        ${CMAKE_CTEST_COMMAND} --output-on-failure
    USES_TERMINAL
)

file(GLOB SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)


add_executable(${PROJECT_NAME}.elf
    ${SOURCES}
)

add_executable(test_pwm.elf
    tests/test_pwm.c
    src/servo.c
)
add_executable(test_thrust.elf
    tests/test_thrust.c
    src/fan_thrust.c
)
add_executable(test_sensor.elf
    tests/test_sensor.c
    src/uart.c
    src/adc.c
    src/sensors.c
)
add_executable(test_ir.elf
    tests/test_ir.c
    src/uart.c
    src/adc.c
    src/sensors.c
)
add_executable(test_steering.elf
    tests/test_steering.c
    src/steering.c
    src/servo.c
    src/fan_thrust.c
    src/adc.c
    src/sensors.c
    src/uart.c
)
add_executable(test_leg1_steering.elf
    tests/test_leg1_steering.c
    src/steering.c
    src/fan_lift.c
    src/fan_thrust.c
    src/gyro_controller.c
    src/imu.c
    src/TWI_290.c
    src/servo.c
    src/adc.c
    src/sensors.c
    src/uart.c
)
add_executable(test_leg1.elf
    tests/test_leg1.c
    src/steering.c
    src/fan_lift.c
    src/fan_thrust.c
    src/gyro_controller.c
    src/imu.c
    src/TWI_290.c
    src/servo.c
    src/adc.c
    src/sensors.c
    src/uart.c
)
add_executable(leg1_test.elf
    tests/leg1_test.c
    src/steering.c
    src/fan_lift.c
    src/fan_thrust.c
    src/gyro_controller.c
    src/imu.c
    src/TWI_290.c
    src/servo.c
    src/adc.c
    src/sensors.c
    src/uart.c
)
add_executable(test_steering_simple.elf
    tests/test_steering_simple.c
    src/steering_simple.c
    src/fan_lift.c
    src/fan_thrust.c
    src/gyro_controller.c
    src/imu.c
    src/TWI_290.c
    src/servo.c
    src/adc.c
    src/sensors.c
    src/uart.c
)
add_executable(test_steering_simple_sweep.elf
    tests/test_steering_simple_sweep.c
    src/steering_simple.c
    src/fan_lift.c
    src/fan_thrust.c
    src/gyro_controller.c
    src/imu.c
    src/TWI_290.c
    src/servo.c
    src/adc.c
    src/sensors.c
    src/uart.c
)
add_executable(test_corner2_to_leg3.elf
    tests/test_corner2_to_leg3.c
    src/steering_simple.c
    src/fan_lift.c
    src/fan_thrust.c
    src/gyro_controller.c
    src/imu.c
    src/TWI_290.c
    src/servo.c
    src/adc.c
    src/sensors.c
    src/uart.c
)
add_executable(test_leg4_no_echo.elf
    tests/test_leg4_no_echo.c
    src/steering_simple.c
    src/fan_lift.c
    src/fan_thrust.c
    src/gyro_controller.c
    src/imu.c
    src/TWI_290.c
    src/servo.c
    src/adc.c
    src/sensors.c
    src/uart.c
)
add_executable(test_steering_sweep.elf
    tests/test_steering_sweep.c
    src/steering.c
    src/fan_lift.c
    src/fan_thrust.c
    src/gyro_controller.c
    src/imu.c
    src/TWI_290.c
    src/servo.c
    src/adc.c
    src/sensors.c
    src/uart.c
)
add_executable(test_sweep_and_leg2.elf
    tests/test_sweep_and_leg2.c
    src/steering.c
    src/fan_lift.c
    src/fan_thrust.c
    src/gyro_controller.c
    src/imu.c
    src/TWI_290.c
    src/servo.c
    src/adc.c
    src/sensors.c
    src/uart.c
)
add_executable(test_lift.elf
    tests/test_lift.c
    src/fan_lift.c
)
add_executable(imu_test.elf
    tests/imu_test.c
    src/imu.c
    src/TWI_290.c
    src/uart.c
)
add_executable(gyro_rotate_test.elf
    tests/gyro_rotate_test.c
    src/gyro_controller.c
    src/imu.c
    src/TWI_290.c
    src/uart.c
    src/servo.c
    src/fan_lift.c
    src/fan_thrust.c
)
add_executable(test_gyro_controller.elf
    tests/test_gyro_controller.c
    src/gyro_controller.c
    src/imu.c
    src/TWI_290.c
    src/uart.c
    src/servo.c
)

target_include_directories(test_pwm.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_thrust.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_sensor.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_ir.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_steering.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_leg1_steering.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_leg1.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(leg1_test.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_steering_simple.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_steering_simple_sweep.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_corner2_to_leg3.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_leg4_no_echo.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_steering_sweep.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_sweep_and_leg2.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(test_lift.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(imu_test.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_include_directories(gyro_rotate_test.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_include_directories(test_gyro_controller.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)


target_include_directories(${PROJECT_NAME}.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_compile_options(${PROJECT_NAME}.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)

target_compile_options(test_thrust.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_options(test_sensor.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_options(test_ir.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_options(test_steering.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_options(test_leg1_steering.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_options(test_leg1.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_options(leg1_test.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_options(test_steering_simple.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_definitions(test_steering_simple.elf PRIVATE
    STEERING_SIMPLE_STATE_UART=1
)
target_compile_options(test_steering_simple_sweep.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_definitions(test_steering_simple_sweep.elf PRIVATE
    STEERING_SIMPLE_STATE_UART=1
)
target_compile_options(test_corner2_to_leg3.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_definitions(test_corner2_to_leg3.elf PRIVATE
    STEERING_SIMPLE_STATE_UART=1
    STEERING_SIMPLE_TEST_START_AT_LEG_2=1
)
target_compile_options(test_leg4_no_echo.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_definitions(test_leg4_no_echo.elf PRIVATE
    STEERING_SIMPLE_STATE_UART=1
    STEERING_SIMPLE_TEST_START_AT_LEG_4=1
)
target_compile_options(test_steering_sweep.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_definitions(test_steering_sweep.elf PRIVATE
    STEERING_SWEEP_TEST_MODE=1
)
target_compile_options(test_sweep_and_leg2.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_definitions(test_sweep_and_leg2.elf PRIVATE
    STEERING_SWEEP_TEST_MODE=1
)
target_compile_options(test_lift.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_options(test_pwm.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_options(imu_test.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_options(gyro_rotate_test.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)
target_compile_options(test_gyro_controller.elf PRIVATE
    -mmcu=${MCU}
    -DF_CPU=${F_CPU}
    -Os
    -Wall
    -Wextra
    -ffunction-sections
    -fdata-sections
)

foreach(test_target
    test_pwm.elf
    test_thrust.elf
    test_sensor.elf
    test_ir.elf
    test_steering.elf
    test_leg1_steering.elf
    test_leg1.elf
    leg1_test.elf
    test_steering_simple.elf
    test_steering_simple_sweep.elf
    test_corner2_to_leg3.elf
    test_leg4_no_echo.elf
    test_steering_sweep.elf
    test_sweep_and_leg2.elf
    test_lift.elf
    imu_test.elf
    gyro_rotate_test.elf
    test_gyro_controller.elf
)
    target_link_options(${test_target} PRIVATE
        -mmcu=${MCU}
        -Wl,--gc-sections
    )
endforeach()

target_link_options(${PROJECT_NAME}.elf PRIVATE
    -mmcu=${MCU}
    -Wl,--gc-sections
)

target_link_libraries(imu_test.elf PRIVATE m)
target_link_libraries(gyro_rotate_test.elf PRIVATE m)
target_link_libraries(test_gyro_controller.elf PRIVATE m)
target_link_libraries(test_leg1_steering.elf PRIVATE m)
target_link_libraries(test_leg1.elf PRIVATE m)
target_link_libraries(leg1_test.elf PRIVATE m)
target_link_libraries(test_steering_simple.elf PRIVATE m)
target_link_libraries(test_steering_simple_sweep.elf PRIVATE m)
target_link_libraries(test_corner2_to_leg3.elf PRIVATE m)
target_link_libraries(test_leg4_no_echo.elf PRIVATE m)
target_link_libraries(test_steering_sweep.elf PRIVATE m)
target_link_libraries(test_sweep_and_leg2.elf PRIVATE m)

set_target_properties(${PROJECT_NAME}.elf PROPERTIES
    OUTPUT_NAME ${PROJECT_NAME}
    SUFFIX ".elf"
)
