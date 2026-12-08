#define F_CPU 16000000UL

#include <stdint.h>
#include <util/delay.h>
#include "fan_lift.h"
#include "fan_thrust.h"
#include "sensors.h"
#include "steering.h"
#include "uart.h"

#define TEST_LOOP_DELAY_MS 250U

static void delay_ms(uint16_t duration_ms)
{
    while (duration_ms >= 10U) {
        _delay_ms(10);
        duration_ms -= 10U;
    }
    while (duration_ms > 0U) {
        _delay_ms(1);
        duration_ms--;
    }
}

static void wait_forever(void)
{
    while (1) {
        delay_ms(1000U);
    }
}

static void report_us1(uint16_t distance_cm)
{
    uart_transmit_string("US1: ");
    if (distance_cm == 122U) {
        uart_transmit_string("no echo (122)");
    } else {
        uart_transmit_uint16(distance_cm);
        uart_transmit_string(" cm");
    }
    uart_transmit_string("\r\n");
}

int main(void)
{
    uint8_t status = steering_init();
    if (status != 0U) {
        uart_transmit_string("Steering initialization failed: ");
        uart_transmit_uint16(status);
        uart_transmit_string("\r\n");
        wait_forever();
    }

    uart_transmit_string("Sweep test starting: right=true, fans=false\r\n");
    uart_transmit_string("Sweep accepts readings from 210 to 250 cm\r\n");
    delay_ms(2000U);

    uint8_t found = steering_sweep(true, false);
    if (found == 0U) {
        uart_transmit_string("No valid sweep angle found; using 180-degree fallback\r\n");
    } else {
        uart_transmit_string("Valid angle found\r\n");
    }

    uart_transmit_string("Starting leg 2\r\n");
    delay_ms(1000U);
    status = steering_start_leg_2(found != 0U);
    if (status != 0U) {
        uart_transmit_string("Could not start leg 2: ");
        uart_transmit_uint16(status);
        uart_transmit_string("\r\n");
        wait_forever();
    }

    while (steering_get_state() != STEERING_COMPLETE) {
        uint16_t distance_cm = sensorsUS_read();
        steering_leg_2_update(distance_cm);
        report_us1(distance_cm);

        delay_ms(TEST_LOOP_DELAY_MS);
    }

    uart_transmit_string("Leg 2 wall detected; left turn complete, fans off\r\n");
    wait_forever();
}
