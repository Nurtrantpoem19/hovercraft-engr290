#define F_CPU 16000000UL

#include <stdint.h>
#include <util/delay.h>
#include "steering_simple.h"
#include "fan_thrust.h"
#include "fan_lift.h"

int main(void)
{
    uint8_t init_status = steering_simple_init();
    if (init_status != 0U) {
        return init_status;
    }

    fan_lift_on();
    fan_on();

    while (1) {
        (void)steering_simple_update();
        _delay_ms(10);
    }
}
