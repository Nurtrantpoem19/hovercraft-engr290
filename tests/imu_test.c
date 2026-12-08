#define F_CPU 16000000UL

#include <stdint.h>
#include <util/delay.h>
#include "TWI_290.h"
#include "imu.h"
#include "uart.h"

#define SAMPLE_INTERVAL_SECONDS 0.06f

static uint8_t count_digits(uint16_t value) {
    uint8_t digits = 1U;
    while (value >= 10U) {
        value /= 10U;
        digits++;
    }
    return digits;
}

static void print_angle_cell(float angle, uint8_t width) {
    int32_t hundredths = (int32_t)(angle * 100.0f + (angle < 0.0f ? -0.5f : 0.5f));
    uint8_t is_neg = (hundredths < 0) ? 1U : 0U;
    uint32_t magnitude = is_neg ? (uint32_t)(-hundredths) : (uint32_t)hundredths;

    uint16_t whole = (uint16_t)(magnitude / 100U);
    uint8_t len = (uint8_t)(is_neg + count_digits(whole) + 3U); /* sign + whole + ".xx" */

    while (len < width) {
        uart_transmit_char(' ');
        len++;
    }

    if (is_neg) {
        uart_transmit_char('-');
    }
    uart_transmit_uint16(whole);
    uart_transmit_char('.');
    uart_transmit_char((char)('0' + (magnitude / 10U) % 10U));
    uart_transmit_char((char)('0' + magnitude % 10U));
}

static const char *body_direction_name(body_direction_t direction) {
    switch (direction) {
    case BODY_DIRECTION_NORTH:
        return "NORTH";
    case BODY_DIRECTION_NORTHEAST:
        return "NORTHEAST";
    case BODY_DIRECTION_EAST:
        return "EAST";
    case BODY_DIRECTION_SOUTHEAST:
        return "SOUTHEAST";
    case BODY_DIRECTION_SOUTH:
        return "SOUTH";
    case BODY_DIRECTION_SOUTHWEST:
        return "SOUTHWEST";
    case BODY_DIRECTION_WEST:
        return "WEST";
    case BODY_DIRECTION_NORTHWEST:
        return "NORTHWEST";
    default:
        return "UNKNOWN";
    }
}

int main(void) {
    uart_init(F_CPU, 9600U);
    TWI_init();

    if (imu_init() != 0U) {
        uart_transmit_string("IMU initialization failed\r\n");
        while (1) {
            _delay_ms(1000);
        }
    }

    uart_transmit_string("IMU angle and yaw test\r\n");
    uart_transmit_string(" Pitch (deg) | Yaw (deg) | Body direction\r\n");
    uart_transmit_string("-------------+-----------+---------------\r\n");

    while (1) {
        if (imu_read() == 0U) {
            convert_accel_raw();
            convert_gyro_raw();
            rotation_update(SAMPLE_INTERVAL_SECONDS);

            print_angle_cell(rotation.pitch, 11U);
            uart_transmit_string("  | ");
            print_angle_cell(rotation.yaw, 10U);
            uart_transmit_string(" | ");
            uart_transmit_string(body_direction_name(body_direction));
            uart_transmit_string("\r\n");
        } else {
            uart_transmit_string("IMU read failed\r\n");
        }

        _delay_ms(60);
    }
}
