#define F_CPU 16000000UL

#include <stdint.h>
#include <util/delay.h>
#include "fan_lift.h"
#include "fan_thrust.h"
#include "gyron_controller.h"

#define UPDATE_INTERVAL_SECONDS 0.06f
#define LOOP_DELAY_MS 20U
#define ROTATE_INTERVAL_MS 5000U
#define SERVO_INITIAL_TARGET_DEGREES 0
#define SERVO_SHIFT_DEGREES 90

static void delay_ms(uint16_t duration_ms) {
    while (duration_ms >= 10U) {
        _delay_ms(10);
        duration_ms -= 10U;
    }
    while (duration_ms > 0U) {
        _delay_ms(1);
        duration_ms--;
    }
}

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

    int16_t target_angle = SERVO_INITIAL_TARGET_DEGREES;
    uint16_t elapsed_ms = 0U;

    while (1) {
        if (gyro_controller_update(UPDATE_INTERVAL_SECONDS) != 0U) {
            _delay_ms(100);
        }

        elapsed_ms += LOOP_DELAY_MS;
        if (elapsed_ms >= ROTATE_INTERVAL_MS) {
            elapsed_ms = 0U;
            target_angle += SERVO_SHIFT_DEGREES;
            if (target_angle >= 360) {
                target_angle = 0;
            }
            (void)changeTargetAngle(target_angle);
        }

        delay_ms(LOOP_DELAY_MS);
    }
}
