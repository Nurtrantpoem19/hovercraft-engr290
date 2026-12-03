#define F_CPU 16000000UL

#include <util/delay.h>
#include "fan_lift.h"
#include "fan_thrust.h"
#include "gyron_controller.h"

#define UPDATE_INTERVAL_SECONDS 0.06f

int main(void) {
    fan_lift_init();
    fan_init();

    if (gyro_controller_init() != 0U) {
        while (1) {
            _delay_ms(1000);
        }
    }

    fan_lift_on();
    fan_on();

    while (1) {
        if (gyro_controller_update(UPDATE_INTERVAL_SECONDS) != 0U) {
            _delay_ms(100);
        }
        _delay_ms(20);
    }
}
