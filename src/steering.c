#include "steering.h"
#include "fan_lift.h"
#include "fan_thrust.h"
#include "imu.h"
#include "sensors.h"
#include "servo.h"
#include "servo2.h"
#include <util/delay.h>

#define LEG1_TRAVEL_DISTANCE_CM 60U
#define LEG1_CORNER_STOP_DISTANCE_CM 30U
#define LEG1_OPENING_DISCREPANCY_CM 30U
#define US_NO_ECHO_CM 122U
#define SERVO_SWEEP_STEP_DEGREES 10U
#define SERVO_SETTLE_MS 100U
#define ULTRASONIC_SENSOR_GAP_MS 60U

typedef enum {
    LEG1_FIND_BACK_WALL,
    LEG1_TRACK_BACK_WALL,
    LEG1_SWEEP_FOR_CORNER,
    LEG1_APPROACH_CORNER,
    LEG2_IDLE
} steering_phase_t;

static steering_state_t current_state = STEERING_LEG_1;
static steering_phase_t current_phase = LEG1_FIND_BACK_WALL;
static uint8_t servo1_angle;
static uint8_t servo2_angle;
static uint8_t scan_angle;
static uint8_t found_back_wall;
static uint8_t found_corner_target;
static uint8_t consecutive_no_echo;
static uint16_t farthest_wall_distance;
static uint16_t initial_back_distance;
static uint16_t last_distance;
static float back_wall_bearing;
static float corner_bearing;

static float normalize_degrees(float angle)
{
    while (angle > 180.0f) {
        angle -= 360.0f;
    }
    while (angle < -180.0f) {
        angle += 360.0f;
    }
    return angle;
}

static uint8_t servo_angle_for_bearing(float bearing)
{
    float angle = 90.0f + normalize_degrees(bearing - rotation.yaw);
    if (angle < 0.0f) {
        angle = 0.0f;
    } else if (angle > 180.0f) {
        angle = 180.0f;
    }

    return (uint8_t)(angle + 0.5f);
}

static void point_servo1_at(float bearing)
{
    uint8_t angle = servo_angle_for_bearing(bearing);
    if (angle != servo1_angle) {
        servo1_angle = angle;
        (void)servo_setAngle(servo1_angle);
    }
}

static void point_servo2_at(float bearing)
{
    uint8_t angle = servo_angle_for_bearing(bearing);
    if (angle != servo2_angle) {
        servo2_angle = angle;
        (void)servo2_setAngle(servo2_angle);
    }
}

static void point_both_at(float bearing)
{
    point_servo1_at(bearing);
    point_servo2_at(bearing);
}

static void fans_off(void)
{
    fan_lift_off();
    fan_off();
}

static void fans_on(void)
{
    fan_lift_on();
    fan_on();
}

static uint8_t distance_is_valid(uint16_t distance)
{
    return distance != 0U && distance != US_NO_ECHO_CM;
}

static uint16_t distance_difference(uint16_t first, uint16_t second)
{
    return (first > second) ? (first - second) : (second - first);
}

static void begin_back_wall_sweep(void)
{
    current_phase = LEG1_FIND_BACK_WALL;
    scan_angle = 0U;
    found_back_wall = 0U;
    farthest_wall_distance = 0U;
    servo1_angle = 0U;
    (void)servo_setAngle(servo1_angle);
    _delay_ms(SERVO_SETTLE_MS);
}

static void begin_corner_sweep(void)
{
    fans_off();
    current_phase = LEG1_SWEEP_FOR_CORNER;
    scan_angle = servo1_angle;
    if (scan_angle >= 180U) {
        scan_angle = 90U;
        servo1_angle = scan_angle;
        (void)servo_setAngle(servo1_angle);
        _delay_ms(SERVO_SETTLE_MS);
    }
    found_corner_target = 0U;
    consecutive_no_echo = 0U;
    farthest_wall_distance = 0U;
}

static void lock_corner_target(void)
{
    if (!found_corner_target) {
        begin_corner_sweep();
        return;
    }

    point_servo1_at(corner_bearing);
    _delay_ms(SERVO_SETTLE_MS);

    last_distance = sensorsUS_read();
    if (!distance_is_valid(last_distance)) {
        begin_corner_sweep();
        return;
    }

    if (last_distance <= LEG1_CORNER_STOP_DISTANCE_CM) {
        fans_off();
        current_state = STEERING_LEG_2;
        current_phase = LEG2_IDLE;
        return;
    }

    current_phase = LEG1_APPROACH_CORNER;
    fans_on();
}

static void update_back_wall_sweep(void)
{
    uint16_t distance = sensorsUS_read();
    last_distance = distance;

    if (distance_is_valid(distance) &&
        (!found_back_wall || distance > farthest_wall_distance)) {
        farthest_wall_distance = distance;
        back_wall_bearing = normalize_degrees(
            rotation.yaw + (float)((int16_t)scan_angle - 90)
        );
        found_back_wall = 1U;
    }

    if (scan_angle < 180U) {
        uint16_t next_angle = (uint16_t)scan_angle + SERVO_SWEEP_STEP_DEGREES;
        scan_angle = (next_angle > 180U) ? 180U : (uint8_t)next_angle;
        servo1_angle = scan_angle;
        (void)servo_setAngle(servo1_angle);
        _delay_ms(SERVO_SETTLE_MS);
        return;
    }

    if (!found_back_wall) {
        begin_back_wall_sweep();
        return;
    }

    point_both_at(back_wall_bearing);
    _delay_ms(SERVO_SETTLE_MS);

    uint16_t sensor1_distance = sensorsUS_read();
    _delay_ms(ULTRASONIC_SENSOR_GAP_MS);
    uint16_t sensor2_distance = sensorsUS2_read();
    last_distance = sensor2_distance;

    if (!distance_is_valid(sensor2_distance)) {
        begin_back_wall_sweep();
        return;
    }

    initial_back_distance = sensor2_distance;
    current_phase = LEG1_TRACK_BACK_WALL;
    fans_on();

    if (!distance_is_valid(sensor1_distance) ||
        distance_difference(sensor1_distance, sensor2_distance) >=
            LEG1_OPENING_DISCREPANCY_CM) {
        begin_corner_sweep();
    }
}

static void update_back_wall_tracking(void)
{
    point_both_at(back_wall_bearing);

    uint16_t sensor1_distance = sensorsUS_read();
    _delay_ms(ULTRASONIC_SENSOR_GAP_MS);
    uint16_t sensor2_distance = sensorsUS2_read();
    last_distance = sensor2_distance;

    if (!distance_is_valid(sensor1_distance) ||
        !distance_is_valid(sensor2_distance) ||
        distance_difference(sensor1_distance, sensor2_distance) >=
            LEG1_OPENING_DISCREPANCY_CM) {
        begin_corner_sweep();
        return;
    }

    if (distance_difference(initial_back_distance, sensor2_distance) >=
        LEG1_TRAVEL_DISTANCE_CM) {
        begin_corner_sweep();
    }
}

static void update_corner_sweep(void)
{
    uint16_t distance = sensorsUS_read();
    last_distance = distance;

    if (!distance_is_valid(distance)) {
        consecutive_no_echo++;
        if (consecutive_no_echo >= 2U && found_corner_target) {
            lock_corner_target();
            return;
        }
    } else {
        consecutive_no_echo = 0U;
        if (!found_corner_target || distance > farthest_wall_distance) {
            farthest_wall_distance = distance;
            corner_bearing = normalize_degrees(
                rotation.yaw + (float)((int16_t)scan_angle - 90)
            );
            found_corner_target = 1U;
        }
    }

    if (scan_angle >= 180U) {
        lock_corner_target();
        return;
    }

    uint16_t next_angle = (uint16_t)scan_angle + SERVO_SWEEP_STEP_DEGREES;
    scan_angle = (next_angle > 180U) ? 180U : (uint8_t)next_angle;
    servo1_angle = scan_angle;
    (void)servo_setAngle(servo1_angle);
    _delay_ms(SERVO_SETTLE_MS);
}

static void update_corner_approach(void)
{
    point_servo1_at(corner_bearing);
    uint16_t distance = sensorsUS_read();
    last_distance = distance;

    if (!distance_is_valid(distance)) {
        fans_off();
        begin_corner_sweep();
        return;
    }

    if (distance <= LEG1_CORNER_STOP_DISTANCE_CM) {
        fans_off();
        current_state = STEERING_LEG_2;
        current_phase = LEG2_IDLE;
    }
}

void steering_init(void)
{
    current_state = STEERING_LEG_1;
    current_phase = LEG1_FIND_BACK_WALL;
    servo1_angle = 90U;
    servo2_angle = 90U;
    scan_angle = 0U;
    found_back_wall = 0U;
    found_corner_target = 0U;
    consecutive_no_echo = 0U;
    farthest_wall_distance = 0U;
    initial_back_distance = 0U;
    last_distance = US_NO_ECHO_CM;
    back_wall_bearing = 0.0f;
    corner_bearing = 0.0f;

    fans_off();
    servo_center();
    servo2_center();
    begin_back_wall_sweep();
}

uint16_t steering_update(void)
{
    switch (current_phase) {
        case LEG1_FIND_BACK_WALL:
            update_back_wall_sweep();
            break;
        case LEG1_TRACK_BACK_WALL:
            update_back_wall_tracking();
            break;
        case LEG1_SWEEP_FOR_CORNER:
            update_corner_sweep();
            break;
        case LEG1_APPROACH_CORNER:
            update_corner_approach();
            break;
        case LEG2_IDLE:
            fans_off();
            break;
    }

    return last_distance;
}

steering_state_t steering_get_state(void)
{
    return current_state;
}
