#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include "gyron_controller.h"
#include "TWI_290.h"
#include "imu.h"
#include "servo.h"
#include "uart.h"

#define SERVO_ANGLE_UPDATE_THRESHOLD 3
#define YAW_CORRECTION_GAIN 1.07f

static int16_t target_heading = 0;
static int16_t last_servo_angle = 90;
static uint8_t servo_angle_initialized = 0U;

static float normalize_yaw(float yaw) {
    while (yaw > 180.0f) {
        yaw -= 360.0f;
    }
    while (yaw < -180.0f) {
        yaw += 360.0f;
    }
    return yaw;
}

static void transmit_yaw(float yaw, uint8_t servo_angle) {
    int32_t yaw_hundredths = (int32_t)(yaw * 100.0f + (yaw < 0.0f ? -0.5f : 0.5f));
    uint32_t magnitude = (yaw_hundredths < 0)
        ? (uint32_t)(-yaw_hundredths)
        : (uint32_t)yaw_hundredths;

    uart_transmit_string("Yaw: ");
    if (yaw_hundredths < 0) {
        uart_transmit_char('-');
    }
    uart_transmit_uint16((uint16_t)(magnitude / 100U));
    uart_transmit_char('.');
    uart_transmit_char((char)('0' + (magnitude / 10U) % 10U));
    uart_transmit_char((char)('0' + magnitude % 10U));
    uart_transmit_string(" deg | Servo: ");
    uart_transmit_uint16(servo_angle);
    uart_transmit_string(" deg\r\n");
}

uint8_t gyro_controller_init(void) {
    uart_init(F_CPU, 9600);
    TWI_init();

    uint8_t status = imu_init();
    if (status != 0U) {
        uart_transmit_string("IMU init failed: ");
        uart_transmit_uint16(status);
        uart_transmit_string("\r\n");
        return status;
    }

    servo_init();
    servo_center();
    target_heading = 0;
    last_servo_angle = 90;
    servo_angle_initialized = 0U;
    uart_transmit_string("Gyro controller ready\r\n");
    return 0;
}

uint8_t changeTargetAngle(int16_t target_angle) {
    if (target_angle < 0 || target_angle >= 360) {
        return 1U;
    }

    target_heading = target_angle;
    return 0U;
}

uint8_t gyro_controller_update(float elapsed_seconds) {
    if (imu_read() != 0U) {
        uart_transmit_string("IMU read failed\r\n");
        return 1;
    }

    convert_accel_raw();
    convert_gyro_raw();
    rotation_update(elapsed_seconds);
    rotation.yaw = normalize_yaw(rotation.yaw);
    imu_update_body_direction();

    // Convert the absolute heading into a local servo angle. Keeping this
    // error normalized allows headings to continue through 180 and wrap at 360.
    float heading_error = normalize_yaw(rotation.yaw - (float)target_heading);
    int16_t servo_angle = (int16_t)(
        90.0f + YAW_CORRECTION_GAIN * heading_error + 0.5f);
    if (servo_angle < 0) {
        servo_angle = 0;
    } else if (servo_angle > 180) {
        servo_angle = 180;
    }

    int16_t servo_delta = servo_angle - last_servo_angle;
    if (servo_angle_initialized == 0U ||
        servo_delta >= SERVO_ANGLE_UPDATE_THRESHOLD ||
        servo_delta <= -SERVO_ANGLE_UPDATE_THRESHOLD) {
        if (servo_setAngle(servo_angle) != 0U) {
            return 2;
        }
        last_servo_angle = servo_angle;
        servo_angle_initialized = 1U;
    }

    transmit_yaw(rotation.yaw, (uint8_t)last_servo_angle);
    return 0;
}
