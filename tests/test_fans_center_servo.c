#define F_CPU 16000000UL

#include "fan_lift.h"
#include "fan_thrust.h"
#include "servo.h"

int main(void) {
    fan_lift_init();
    fan_init();
    servo_init();

    fan_lift_on();
    servo_center();
    fan_on();

    while (1) {
        // Keep both fans running with servo 1 centered.
    }
}
