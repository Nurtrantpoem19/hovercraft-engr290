#define F_CPU 16000000UL

#include <stdint.h>
#include <util/delay.h>
#include "steering.h"
#include "fan_thrust.h"
#include "fan_lift.h"
#include "sensors.h"

#define WALL_DISTANCE_CM 160U
#define US_NO_ECHO_CM 122U


int main(void)
{
    uint8_t init_status = steering_init();
    if (init_status != 0U) {
        return init_status;
    }

    fan_lift_on();
    fan_on();

    while(1)
    {
        if(steering_update() == 0)
        {
            break;
        }

        _delay_ms(10);
    }
}
