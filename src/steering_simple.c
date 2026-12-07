#include "steering_simple.h"
#include "fan_lift.h"
#include "fan_thrust.h"
#include "gyron_controller.h"
#include "sensors.h"
#include "servo.h"
#include <stdbool.h>
#include <util/delay.h>

#define SIMPLE_NEAR_MIN_CM 80U 
#define SIMPLE_NEAR_MAX_CM 100U
#define SIMPLE_NEAR_CONSISTENT_READINGS 3U
#define SIMPLE_LEG_2_HEADING 190
#define SIMPLE_TURN_SERVO_ANGLE 180
#define SIMPLE_SIDE_WALL_MIN 55U
#define SIMPLE_SIDE_WALL_MAX 100U
#define SIMPLE_FAR_WALL_MIN_CM 210U
#define SIMPLE_FAR_WALL_MAX_CM 250U
#define SIMPLE_FAR_WALL_CONSISTENT_READINGS 3U
#define SIMPLE_FAR_WALL_TOLERANCE_CM 20U
#define SIMPLE_GYRO_UPDATE_INTERVAL_SECONDS 0.06f
#define SIMPLE_GYRO_LOOP_DELAY_MS 20U

static steering_simple_state_t steering_simple_state = STEERING_SIMPLE_LEG_1;
static uint8_t near_count;
static uint8_t far_wall_count;
static uint16_t previous_far_wall_distance_cm;

static void update_gyro_for_ms(uint16_t duration_ms);

static int16_t sweep_for_distance(
    uint16_t min_distance_cm,
    uint16_t max_distance_cm,
    bool right)
{
    if (min_distance_cm > max_distance_cm) {
        return -1;
    }

    for (;;) {
        int16_t angle = right ? 180 : 0;
        int16_t step = right ? -10 : 10;

        while (angle >= 0 && angle <= 180) {
            if (servo_setAngle(angle) != 0U) {
                return -1;
            }
            _delay_ms(100);

            uint16_t distance_cm = 0U;
            if (sensorsUS_read_stable_distance(&distance_cm) != 0U &&
                distance_cm >= min_distance_cm &&
                distance_cm <= max_distance_cm) {
                return angle;
            }

            angle += step;
        }

        if (servo_setAngle(130) != 0U) {
            return -1;
        }
        fan_lift_on();
        fan_on();
        _delay_ms(1000);
        fan_off();
        fan_lift_off();
    }
}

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

static uint8_t update_gyro_controller(void)
{
    uint8_t status =
        gyro_controller_update(SIMPLE_GYRO_UPDATE_INTERVAL_SECONDS);
    if (status != 0U) {
        _delay_ms(100);
    }

    return status;
}

static void update_leg_1(uint16_t distance_cm)
{
    if (distance_cm >= SIMPLE_NEAR_MIN_CM &&
        distance_cm <= SIMPLE_NEAR_MAX_CM) {
        if (near_count < SIMPLE_NEAR_CONSISTENT_READINGS) {
            near_count++;
        }
    } else {
        near_count = 0U;
    }

    if (near_count >= SIMPLE_NEAR_CONSISTENT_READINGS)
    {
            near_count = 0U;
            far_wall_count = 0U;
            steering_simple_state = STEERING_SIMPLE_CORNER_1;
            fan_lift_off();
            fan_off();
            update_gyro_for_ms(2000U);
        
    } else {
        update_gyro_controller();
    }
}

static void update_leg_2(uint16_t distance_cm)
{
    if (distance_cm >= SIMPLE_NEAR_MIN_CM &&
        distance_cm <= SIMPLE_NEAR_MAX_CM) {
        if (near_count < SIMPLE_NEAR_CONSISTENT_READINGS) {
            near_count++;
        }
    } else {
        near_count = 0U;
    }

    if (near_count >= SIMPLE_NEAR_CONSISTENT_READINGS) {
        near_count = 0U;
        fan_off();
        fan_lift_off();
        steering_simple_state = STEERING_SIMPLE_COMPLETE;
    } else {
        (void)update_gyro_controller();
    }
}

static void update_gyro_for_ms(uint16_t duration_ms)
{
    while (duration_ms >= SIMPLE_GYRO_LOOP_DELAY_MS) {
        (void)update_gyro_controller();
        delay_ms(SIMPLE_GYRO_LOOP_DELAY_MS);
        duration_ms -= SIMPLE_GYRO_LOOP_DELAY_MS;
    }

    if (duration_ms > 0U) {
        delay_ms(duration_ms);
    }
}

static void moveto_SideWall(void)
{
    while(1)
    {
        fan_on();
        fan_lift_on();
        update_gyro_for_ms(1000);
        fan_off();
        fan_lift_off();
        update_gyro_for_ms(2000);

        uint16_t distance_cm = 0U;
        if (sensorsUS_read_stable_distance(&distance_cm) != 0U &&
            distance_cm < 30U) {
            fan_off();
            fan_lift_off();
            break;
        }

    }

}

static void update_corner_1(uint16_t distance_cm)
{
    (void)distance_cm;
    (void)changeTargetAngle(280);
    moveto_SideWall();
    if (changeTargetAngle(SIMPLE_LEG_2_HEADING) == 0U) {
        near_count = 0U;
        steering_simple_state = STEERING_SIMPLE_LEG_2;
        fan_on();
        fan_lift_on();
    }

    // scan forward, scan right 90 degrees relative to current servo angle.
    // then lock on use update gyro contrller to that 
    // if based on imu direction, the direction is not facing eastward, then clamp at 180 pulse fans until it is at least north.
    


}



uint8_t steering_simple_init(void)
{
    fan_lift_init();
    fan_init();
    sensorsUS_init();

    uint8_t status = gyro_controller_init();
    _delay_ms(150);
    if (status != 0U) {
        fan_lift_off();
        fan_off();
        return status;
    }

    steering_simple_state = STEERING_SIMPLE_LEG_1;
    near_count = 0U;
    far_wall_count = 0U;
    previous_far_wall_distance_cm = 0U;
    return 0U;
}

uint16_t steering_simple_update(void)
{
    uint16_t distance_cm = sensorsUS_read();

    switch (steering_simple_state) {
    case STEERING_SIMPLE_LEG_1:
        update_leg_1(distance_cm);
        break;
    case STEERING_SIMPLE_CORNER_1:
        update_corner_1(distance_cm);
        break;
    case STEERING_SIMPLE_LEG_2:
        update_leg_2(distance_cm);
        break;
    case STEERING_SIMPLE_COMPLETE:
        break;
    default:
        break;
    }

    return distance_cm;
}

steering_simple_state_t steering_simple_get_state(void)
{
    return steering_simple_state;
}
