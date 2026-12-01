#define F_CPU 16000000UL

#include <stdint.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>
#include "../include/adc.h"
#include "../include/fan_lift.h"
#include "../include/fan_thrust.h"
#include "../include/imu.h"
#include "../include/sensors.h"
#include "../include/servo.h"
#include "../include/servo2.h"
#include "../include/steering.h"
#include "../include/TWI_290.h"
#include "../include/uart.h"

static volatile uint32_t system_millis;
static uint32_t last_imu_update_ms;

ISR(TIMER2_COMPA_vect) {
    system_millis++;
}

static uint32_t millis(void) {
    uint32_t current_millis;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        current_millis = system_millis;
    }
    return current_millis;
}

static void timer2_init(void) {
    TCCR2A = (1 << WGM21);
    TCCR2B = (1 << CS22);
    OCR2A = 249U;
    TIMSK2 = (1 << OCIE2A);
    sei();
    last_imu_update_ms = millis();
}

static void imu_update_if_due(void) {
    uint32_t now = millis();
    uint32_t elapsed_ms = now - last_imu_update_ms;
    if (elapsed_ms < 20U) {
        return;
    }
    last_imu_update_ms = now;

    if (imu_read() != 0U) {
        return;
    }

    convert_accel_raw();
    convert_gyro_raw();
    rotation_update((float)elapsed_ms / 1000.0f);
}

static void print_state(steering_state_t state) {
    switch (state) {
        case STEERING_LEG_1:
            uart_transmit_string("LEG 1");
            break;
        case STEERING_LEG_2:
            uart_transmit_string("LEG 2");
            break;
        default:
            uart_transmit_string("UNKNOWN");
            break;
    }
}

int main(void) {
    uart_init(F_CPU, 9600);
    adc_init();
    fan_lift_init();
    fan_init();
    servo_init();
    servo2_init();
    sensorsUS_init();
    TWI_init();

    uint8_t imu_status = imu_init();
    if (imu_status != 0U) {
        fan_lift_off();
        fan_off();
        uart_transmit_string("IMU initialization failed: ");
        uart_transmit_uint16(imu_status);
        uart_transmit_string("\r\n");
        while (1) {
            _delay_ms(1000);
        }
    }

    timer2_init();
    steering_init();
    uart_transmit_string("Leg 1 steering initialized\r\n");

    while (1) {
        imu_update_if_due();
        uint16_t distance = steering_update();
        uart_transmit_string("US cm: ");
        uart_transmit_uint16(distance);
        uart_transmit_string(" | state: ");
        print_state(steering_get_state());
        uart_transmit_string("\r\n");
        _delay_ms(20);
    }
}
