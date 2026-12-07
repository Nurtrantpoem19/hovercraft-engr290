#define F_CPU 16000000UL

#include <stdint.h>
#include <util/delay.h>
#include "fan_lift.h"
#include "fan_thrust.h"
#include "gyron_controller.h"
#include "imu.h"
#include "sensors.h"
#include "servo.h"
#include "uart.h"

#define UPDATE_INTERVAL_SECONDS 0.06f
#define US_NO_ECHO_CM 122U
#define US1_NEAR_MIN_CM 75U
#define US1_NEAR_MAX_CM 95U
#define US1_FAR_THRESHOLD_CM 200U
#define US1_WALL_DISTANCE_TARGET_CM 200U
#define US1_WALL_DISTANCE_TOLERANCE_CM 20U
#define NEAR_CONSISTENT_READINGS 3U
#define FAR_CONSISTENT_READINGS 3U
#define US1_CONSISTENCY_TOLERANCE_CM 50U
#define STUCK_CHECK_READINGS 10U
#define STUCK_DISTANCE_TOLERANCE_CM 5U
#define SERVO_TURN_ANGLE 160U
#define IMPACT_SWEEP_OFFSET_DEGREES 90U
#define RIGHT_TURN_TARGET_DEGREES 90.0f
#define LEG2_INITIAL_ANGLE_OFFSET_DEGREES 30.0f
#define LEG2_ANGLE_RAMP_RATE_DPS 10.0f
#define WALL_IMPACT_ACCEL_DELTA_G 1.2f
#define SERVO_SWEEP_STEP_DEGREES 5U
#define SERVO_SWEEP_STEP_DELAY_MS 100U
#define FULL_SWEEP_STEPS (360U / SERVO_SWEEP_STEP_DEGREES)

typedef enum {
    LEG1_GYRO_STEERING,
    LEG2_GYRO_STEERING
} leg1_phase_t;

static float leg2_servo_angle;
static float leg2_target_angle;
static float leg2_yaw_reference;
static vector3_t previous_leg2_accel;
static uint8_t leg2_accel_reference_valid;

static uint8_t stuck_reading_count;
static uint16_t stuck_min_distance_cm;
static uint16_t stuck_max_distance_cm;

static void reset_us1_stuck_check(void) {
    stuck_reading_count = 0U;
    stuck_min_distance_cm = 0U;
    stuck_max_distance_cm = 0U;
}

static uint8_t us1_indicates_stuck(uint16_t distance_cm) {
    if (distance_cm == US_NO_ECHO_CM) {
        reset_us1_stuck_check();
        return 0U;
    }

    if (stuck_reading_count == 0U) {
        stuck_min_distance_cm = distance_cm;
        stuck_max_distance_cm = distance_cm;
        stuck_reading_count = 1U;
    } else {
        uint16_t next_min_cm = (distance_cm < stuck_min_distance_cm)
            ? distance_cm
            : stuck_min_distance_cm;
        uint16_t next_max_cm = (distance_cm > stuck_max_distance_cm)
            ? distance_cm
            : stuck_max_distance_cm;

        if ((next_max_cm - next_min_cm) > STUCK_DISTANCE_TOLERANCE_CM) {
            stuck_min_distance_cm = distance_cm;
            stuck_max_distance_cm = distance_cm;
            stuck_reading_count = 1U;
        } else {
            stuck_min_distance_cm = next_min_cm;
            stuck_max_distance_cm = next_max_cm;
            if (stuck_reading_count < STUCK_CHECK_READINGS) {
                stuck_reading_count++;
            }
        }
    }

    return (stuck_reading_count >= STUCK_CHECK_READINGS);
}

static void report_us1(uint16_t distance_cm) {
    uart_transmit_string("US1: ");
    if (distance_cm == US_NO_ECHO_CM) {
        uart_transmit_string("no echo (122)\r\n");
    } else {
        uart_transmit_uint16(distance_cm);
        uart_transmit_string(" cm\r\n");
    }
}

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

static float normalize_yaw_delta(float yaw_delta) {
    if (yaw_delta > 180.0f) {
        yaw_delta -= 360.0f;
    } else if (yaw_delta < -180.0f) {
        yaw_delta += 360.0f;
    }
    return yaw_delta;
}

static void begin_leg2_gyro_steering(uint16_t target_angle, uint8_t start_short) {
    leg2_target_angle = (float)target_angle;
    leg2_servo_angle = leg2_target_angle -
        (start_short ? LEG2_INITIAL_ANGLE_OFFSET_DEGREES : 0.0f);
    if (leg2_servo_angle < 0.0f) {
        leg2_servo_angle = 0.0f;
    }
    leg2_yaw_reference = rotation.yaw;
    (void)servo_setAngle((int16_t)(leg2_servo_angle + 0.5f));
}

static uint8_t update_leg2_gyro_steering(void) {
    if (gyro_controller_update_heading(UPDATE_INTERVAL_SECONDS) != 0U) {
        return 1U;
    }

    float ramp_step = LEG2_ANGLE_RAMP_RATE_DPS * UPDATE_INTERVAL_SECONDS;
    if (leg2_servo_angle < leg2_target_angle) {
        leg2_servo_angle += ramp_step;
        if (leg2_servo_angle > leg2_target_angle) {
            leg2_servo_angle = leg2_target_angle;
        }
    } else if (leg2_servo_angle > leg2_target_angle) {
        leg2_servo_angle -= ramp_step;
        if (leg2_servo_angle < leg2_target_angle) {
            leg2_servo_angle = leg2_target_angle;
        }
    }

    float yaw_change = normalize_yaw_delta(rotation.yaw - leg2_yaw_reference);
    float servo_angle = leg2_servo_angle + yaw_change;
    if (servo_angle < 0.0f) {
        servo_angle = 0.0f;
    } else if (servo_angle > 180.0f) {
        servo_angle = 180.0f;
    }

    return servo_setAngle((int16_t)(servo_angle + 0.5f));
}

static void reset_leg2_impact_detection(void) {
    leg2_accel_reference_valid = 0U;
}

static uint8_t leg2_wall_impact_detected(void) {
    if (leg2_accel_reference_valid == 0U) {
        previous_leg2_accel = accel;
        leg2_accel_reference_valid = 1U;
        return 0U;
    }

    float delta_x = accel.x - previous_leg2_accel.x;
    float delta_y = accel.y - previous_leg2_accel.y;
    float delta_z = accel.z - previous_leg2_accel.z;
    float accel_delta_g = sqrtf(
        delta_x * delta_x + delta_y * delta_y + delta_z * delta_z
    );
    previous_leg2_accel = accel;

    return (accel_delta_g >= WALL_IMPACT_ACCEL_DELTA_G);
}

static void pause_for_wall_and_sweep_right(void) {
    fan_off();
    fan_lift_off();
    uart_transmit_string("Recovery sweep started; fans paused, sweeping right\r\n");

    int16_t current_angle = (int16_t)(leg2_servo_angle +
        normalize_yaw_delta(rotation.yaw - leg2_yaw_reference) + 0.5f);
    if (current_angle < 0) {
        current_angle = 0;
    } else if (current_angle > 180) {
        current_angle = 180;
    }

    int16_t sweep_angle = current_angle + (int16_t)IMPACT_SWEEP_OFFSET_DEGREES;
    if (sweep_angle > 180) {
        sweep_angle = 180;
    }

    uint16_t best_angle = (uint16_t)sweep_angle;
    uint16_t best_distance_cm = 0xFFFFU;
    while (1) {
        // Move first and let the servo settle before restarting US1 readings.
        if (servo_setAngle(sweep_angle) != 0U) {
            break;
        }
        delay_ms(SERVO_SWEEP_STEP_DELAY_MS);

        uint16_t distance_cm = sensorsUS_read();
        report_us1(distance_cm);
        if (distance_cm != US_NO_ECHO_CM) {
            uint16_t difference = (distance_cm > US1_WALL_DISTANCE_TARGET_CM)
                ? (distance_cm - US1_WALL_DISTANCE_TARGET_CM)
                : (US1_WALL_DISTANCE_TARGET_CM - distance_cm);
            uint16_t best_difference = (best_distance_cm > US1_WALL_DISTANCE_TARGET_CM)
                ? (best_distance_cm - US1_WALL_DISTANCE_TARGET_CM)
                : (US1_WALL_DISTANCE_TARGET_CM - best_distance_cm);

            if (best_distance_cm == 0xFFFFU || difference < best_difference) {
                best_distance_cm = distance_cm;
                best_angle = (uint16_t)sweep_angle;
            }

            if (difference <= US1_WALL_DISTANCE_TOLERANCE_CM) {
                best_distance_cm = distance_cm;
                best_angle = (uint16_t)sweep_angle;
                break;
            }
        }

        if (sweep_angle >= 180) {
            break;
        }
        sweep_angle += (int16_t)SERVO_SWEEP_STEP_DEGREES;
        if (sweep_angle > 180) {
            sweep_angle = 180;
        }
    }

    (void)servo_setAngle((int16_t)best_angle);
    delay_ms(SERVO_SWEEP_STEP_DELAY_MS);
    if (best_distance_cm != 0xFFFFU) {
        uart_transmit_string("Impact sweep locked US1 reading: ");
        uart_transmit_uint16(best_distance_cm);
        uart_transmit_string(" cm at servo angle ");
        uart_transmit_uint16(best_angle);
        uart_transmit_string(" deg\r\n");
    } else {
        uart_transmit_string("No valid US1 readings during impact sweep; keeping sweep limit\r\n");
    }

    reset_leg2_impact_detection();
    reset_us1_stuck_check();
    fan_lift_on();
    fan_on();
}

static uint8_t full_360_sweep(uint16_t *far_wall_servo_angle) {
    // A 360-degree sweep is the total servo travel: 135 -> 180 -> 0 -> 135.
    uint16_t sweep_angle = SERVO_TURN_ANGLE;
    int8_t sweep_direction = 1;
    uint8_t consistent_count = 0U;
    uint8_t sweep_steps = 0U;
    uint16_t previous_distance_cm = 0U;

    (void)servo_setAngle((int16_t)sweep_angle);

    while (sweep_steps < FULL_SWEEP_STEPS &&
           consistent_count < FAR_CONSISTENT_READINGS) {
        if (sweep_direction > 0) {
            if (sweep_angle >= 180U) {
                sweep_direction = -1;
            }
        } else if (sweep_angle == 0U) {
            sweep_direction = 1;
        }

        if (sweep_direction > 0) {
            sweep_angle += SERVO_SWEEP_STEP_DEGREES;
        } else {
            sweep_angle -= SERVO_SWEEP_STEP_DEGREES;
        }

        sweep_steps++;
        (void)servo_setAngle((int16_t)sweep_angle);
        delay_ms(SERVO_SWEEP_STEP_DELAY_MS);

        uint16_t distance_cm = sensorsUS_read();
        report_us1(distance_cm);

        if (distance_cm != US_NO_ECHO_CM &&
            distance_cm > US1_FAR_THRESHOLD_CM) {
            uint16_t difference = (distance_cm > previous_distance_cm)
                ? (distance_cm - previous_distance_cm)
                : (previous_distance_cm - distance_cm);

            if (consistent_count == 0U ||
                difference > US1_CONSISTENCY_TOLERANCE_CM) {
                consistent_count = 1U;
            } else {
                consistent_count++;
            }
            previous_distance_cm = distance_cm;
        } else {
            // Reject 122 and readings at or below 200 cm.
            consistent_count = 0U;
        }

        if (consistent_count >= FAR_CONSISTENT_READINGS) {
            *far_wall_servo_angle = sweep_angle;
            uart_transmit_string("US1 far wall found consistently\r\n");
            return 1U;
        }
    }

    uart_transmit_string("US1 far wall not found in one sweep\r\n");
    return 0U;
}

int main(void) {
    fan_lift_init();
    fan_init();

    if (gyro_controller_init() != 0U) {
        while (1) {
            _delay_ms(1000);
        }
    }

    // Ultrasonic timing uses Timer1, so initialize it after the servo.
    sensorsUS_init();
    fan_lift_on();
    fan_on();

    leg1_phase_t phase = LEG1_GYRO_STEERING;
    uint8_t near_count = 0U;
    uint8_t stuck_reported = 0U;
    uint8_t stuck_detected = 0U;

    while (1) {
        uint16_t distance_cm = sensorsUS_read();
        report_us1(distance_cm);

        stuck_detected = us1_indicates_stuck(distance_cm);
        if (stuck_detected != 0U) {
            if (stuck_reported == 0U) {
                uart_transmit_string("US1 readings nearly unchanged; craft may be stuck\r\n");
                stuck_reported = 1U;
            }
        } else {
            stuck_reported = 0U;
        }

        if (phase == LEG1_GYRO_STEERING) {
            if (distance_cm >= US1_NEAR_MIN_CM &&
                distance_cm <= US1_NEAR_MAX_CM) {
                if (near_count < NEAR_CONSISTENT_READINGS) {
                    near_count++;
                }
            } else {
                near_count = 0U;
            }

            if (near_count >= NEAR_CONSISTENT_READINGS) {
                // Map the initial turn angle into the gyro controller's
                // 90-degree-centered servo range.
                rotation.yaw = (float)SERVO_TURN_ANGLE - 90.0f;
                (void)servo_setAngle((int16_t)SERVO_TURN_ANGLE);
                fan_lift_off();
                fan_off();
                _delay_ms(990);
                uart_transmit_string("Starting back wall scan\r\n");

                reset_us1_stuck_check();
                stuck_reported = 0U;
                uint16_t far_wall_servo_angle = SERVO_TURN_ANGLE;
                uint8_t far_wall_found = full_360_sweep(&far_wall_servo_angle);

                if (far_wall_found != 0U) {
                    begin_leg2_gyro_steering(far_wall_servo_angle, 1U);
                    uart_transmit_string("Back wall found; soft approaching leg 2 angle\r\n");
                } else {
                    // If the sweep misses, start leg 2 with full-right bias.
                    rotation.yaw = 90.0f;
                    begin_leg2_gyro_steering(180U, 0U);
                    uart_transmit_string("Back wall not found; starting leg 2 full right\r\n");
                }
                // Set the heading and reduced servo angle before restoring thrust.
                fan_lift_on();
                fan_on();
                phase = LEG2_GYRO_STEERING;
                reset_leg2_impact_detection();
                near_count = 0U;
            } else if (gyro_controller_update(UPDATE_INTERVAL_SECONDS) != 0U) {
                _delay_ms(100);
            }
        } else if (phase == LEG2_GYRO_STEERING) {
            // Leg 2 follows gyro steering without reusing leg 1's near trigger.
            if (stuck_detected != 0U) {
                pause_for_wall_and_sweep_right();
                stuck_reported = 0U;
            } else if (update_leg2_gyro_steering() != 0U) {
                _delay_ms(100);
            } else if (leg2_wall_impact_detected() != 0U) {
                pause_for_wall_and_sweep_right();
            }
        }

        _delay_ms(20);
    }
}
