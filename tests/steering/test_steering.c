#include <assert.h>
#include <stdint.h>

#include "fan_lift.h"
#include "fan_thrust.h"
#include "gyron_controller.h"
#include "imu.h"
#include "sensors.h"
#include "steering.h"

static uint16_t sensor_distance_cm;
static int16_t gyro_target_heading;
static uint8_t gyro_init_status;
static uint8_t gyro_update_status;
static uint8_t lift_fan_on;
static uint8_t thrust_fan_on;

rotation_t rotation;

void fan_lift_init(void)
{
    lift_fan_on = 0U;
}

void fan_lift_on(void)
{
    lift_fan_on = 1U;
}

void fan_lift_off(void)
{
    lift_fan_on = 0U;
}

void fan_init(void)
{
    thrust_fan_on = 0U;
}

void fan_on(void)
{
    thrust_fan_on = 1U;
}

void fan_off(void)
{
    thrust_fan_on = 0U;
}

uint8_t gyro_controller_init(void)
{
    return gyro_init_status;
}

uint8_t gyro_controller_update(float elapsed_seconds)
{
    (void)elapsed_seconds;
    return gyro_update_status;
}

uint8_t changeTargetAngle(int16_t target_angle)
{
    if (target_angle < 0 || target_angle >= 360) {
        return 1U;
    }

    gyro_target_heading = target_angle;
    return 0U;
}

void sensorsUS_init(void)
{
}

uint16_t sensorsUS_read(void)
{
    return sensor_distance_cm;
}

static void reset_test_state(void)
{
    sensor_distance_cm = 122U;
    gyro_target_heading = -1;
    gyro_init_status = 0U;
    gyro_update_status = 0U;
    lift_fan_on = 0U;
    thrust_fan_on = 0U;
    rotation.yaw = 0.0f;
}

static void initialize_steering(void)
{
    assert(steering_init() == 0U);
    fan_lift_on();
    fan_on();
}

static void test_no_echo_does_not_trigger_turn(void)
{
    reset_test_state();
    initialize_steering();

    for (uint8_t reading = 0U; reading < 4U; reading++) {
        (void)steering_update();
    }

    assert(steering_get_state() == STEERING_LEG_1);
    assert(gyro_target_heading == -1);
    assert(lift_fan_on != 0U);
    assert(thrust_fan_on != 0U);
}

static void test_turns_after_consistent_near_readings(void)
{
    reset_test_state();
    initialize_steering();
    sensor_distance_cm = 10U;

    (void)steering_update();
    (void)steering_update();
    assert(steering_get_state() == STEERING_LEG_1);
    assert(gyro_target_heading == -1);
    assert(lift_fan_on != 0U);
    assert(thrust_fan_on != 0U);

    (void)steering_update();
    assert(gyro_target_heading == 250);
    assert(steering_get_state() == CORNER_1);
    assert(lift_fan_on != 0U);
    assert(thrust_fan_on != 0U);

    rotation.yaw = -110.0f;
    (void)steering_update();
    assert(steering_get_state() == STEERING_LEG_2);
    assert(lift_fan_on != 0U);
    assert(thrust_fan_on != 0U);
}

static void test_invalid_turn_target_leaves_fans_on(void)
{
    reset_test_state();
    initialize_steering();

    assert(steering_turn_to(360) != 0U);
    assert(lift_fan_on != 0U);
    assert(thrust_fan_on != 0U);
}

int main(void)
{
    test_no_echo_does_not_trigger_turn();
    test_turns_after_consistent_near_readings();
    test_invalid_turn_target_leaves_fans_on();
    return 0;
}
