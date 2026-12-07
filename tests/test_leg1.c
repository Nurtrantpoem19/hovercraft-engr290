#define F_CPU 16000000UL

#include <util/delay.h>
#include "fan_lift.h"
#include "fan_thrust.h"
#include "steering.h"
#include "uart.h"

int main(void)
{
    uint8_t init_status = steering_init();
    if (init_status != 0U) {
        fan_lift_off();
        fan_off();
        uart_transmit_string("Steering init failed: ");
        uart_transmit_uint16(init_status);
        uart_transmit_string("\r\n");
        return init_status;
    }

    fan_lift_on();
    fan_on();

    steering_state_t previous_state = steering_get_state();
    while (1) {
        (void)steering_update();
        steering_state_t state = steering_get_state();

        if (previous_state == STEERING_LEG_1 &&
            state != STEERING_LEG_1) {
            fan_lift_off();
            fan_off();
            uart_transmit_string("Far wall detected; phase is CORNER_1, stopping\r\n");
            return 0;
        }

        previous_state = state;
        _delay_ms(20);
    }
}
