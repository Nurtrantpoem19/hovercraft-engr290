#define F_CPU 16000000UL

#include <util/delay.h>
#include "fan_lift.h"
#include "fan_thrust.h"
#include "steering.h"
#include "uart.h"

static void wait_forever(void)
{
    while (1) {
        _delay_ms(1000);
    }
}

int main(void)
{
    if (steering_init() != 0U) {
        fan_lift_off();
        fan_off();
        wait_forever();
    }

    fan_lift_on();
    fan_on();
    uart_transmit_string("Leg 1 steering test started\r\n");

    steering_state_t previous_state = steering_get_state();
    while (1) {
        (void)steering_update();
        steering_state_t current_state = steering_get_state();

        if (previous_state == STEERING_LEG_1 &&
            current_state != STEERING_LEG_1) {
            fan_lift_off();
            fan_off();
            uart_transmit_string("Corner 1 reached; stopping test\r\n");
            wait_forever();
        }

        previous_state = current_state;
        _delay_ms(100);
    }
}
