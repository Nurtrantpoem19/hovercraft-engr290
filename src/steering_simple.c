#include "steering_simple.h"
#include "fan_lift.h"
#include "fan_thrust.h"
#include "gyron_controller.h"
#include "sensors.h"
#include "servo.h"
#ifdef STEERING_SIMPLE_STATE_UART
#include "uart.h"
#endif
#include <stdbool.h>
#include <util/delay.h>

#define SIMPLE_NEAR_MIN_CM 80U 
#define SIMPLE_NEAR_MAX_CM 100U
#define SIMPLE_NEAR_CONSISTENT_READINGS 3U
#define SIMPLE_LEG_2_STOP_DISTANCE_CM 110U
#define SIMPLE_LEG_2_HEADING 190
#define SIMPLE_TURN_SERVO_ANGLE 180
#define SIMPLE_SIDE_WALL_MIN 55U
#define SIMPLE_SIDE_WALL_MAX 100U
#define SIMPLE_FAR_WALL_MIN_CM 210U
#define SIMPLE_FAR_WALL_MAX_CM 250U
#define SIMPLE_FAR_WALL_CONSISTENT_READINGS 3U
#define SIMPLE_FAR_WALL_TOLERANCE_CM 20U
#define SIMPLE_US_NO_ECHO_CM 122U
#define SIMPLE_GYRO_UPDATE_INTERVAL_SECONDS 0.06f
#define SIMPLE_GYRO_LOOP_DELAY_MS 20U

static steering_simple_state_t steering_simple_state = STEERING_SIMPLE_LEG_1;
static uint8_t near_count;
static uint8_t far_wall_count;
static uint16_t previous_far_wall_distance_cm;
static bool leg_2_warmup_complete;
static bool leg_4_warmup_complete;

static void update_gyro_for_ms(uint16_t duration_ms);
static uint8_t update_gyro_controller(void);

static void enter_state(steering_simple_state_t state)
{
    steering_simple_state = state;
    if (state == STEERING_SIMPLE_LEG_2) {
        leg_2_warmup_complete = false;
    } else if (state == STEERING_SIMPLE_LEG_4) {
        leg_4_warmup_complete = false;
    }

#ifdef STEERING_SIMPLE_STATE_UART
    uart_transmit_string("Steering state: ");
    switch (state) {
    case STEERING_SIMPLE_LEG_1:
        uart_transmit_string("LEG_1");
        break;
    case STEERING_SIMPLE_CORNER_1:
        uart_transmit_string("CORNER_1");
        break;
    case STEERING_SIMPLE_LEG_2:
        uart_transmit_string("LEG_2");
        break;
    case STEERING_SIMPLE_CORNER_2:
        uart_transmit_string("CORNER_2");
        break;
    case STEERING_SIMPLE_LEG_3:
        uart_transmit_string("LEG_3");
        break;
    case STEERING_SIMPLE_LEG_4:
        uart_transmit_string("LEG_4");
        break;
    case STEERING_SIMPLE_COMPLETE:
        uart_transmit_string("COMPLETE");
        break;
    default:
        uart_transmit_string("UNKNOWN");
        break;
    }
    uart_transmit_string("\r\n");
#endif
}

static int16_t sweep_for_distance(
    uint16_t min_distance_cm,
    uint16_t max_distance_cm,
   uint16_t current_heading,
bool right,
bool fans)
{
    if (min_distance_cm > max_distance_cm) {
        return -1;
    }
    if(!fans)
    {
        fan_off();
        fan_lift_off();
    }
    int8_t step = 0;
    step = right ? 10 : -10;
    uint16_t new_heading = current_heading;
    while(1)
    {
        changeTargetAngle(new_heading);
        update_gyro_controller();
        _delay_ms(100);
        uint16_t distance = sensorsUS_read_stable_distance(0);
        if(distance > min_distance_cm && (distance < max_distance_cm))
        {
            break;
        }
        new_heading += step;

    }
    return new_heading;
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
            enter_state(STEERING_SIMPLE_CORNER_1);
            fan_lift_off();
            fan_off();
            update_gyro_for_ms(500U);
        
    } else {
        update_gyro_controller();
    }
}

static void update_leg_2(uint16_t distance_cm)
{
    update_gyro_for_ms(300U);
    fan_off();
    fan_lift_off();
    update_gyro_for_ms(200U);
    //changeTargetAngle(sweep_for_distance(180, 240, 170, true, false));
    if (distance_cm < SIMPLE_LEG_2_STOP_DISTANCE_CM) {
        near_count = 0U;
        fan_off();
        fan_lift_off();
        update_gyro_for_ms(200U);
        enter_state(STEERING_SIMPLE_CORNER_2);
        return;
    }
    //
    // if (distance_cm >= SIMPLE_NEAR_MIN_CM &&
    //     distance_cm <= SIMPLE_NEAR_MAX_CM) {
    //     if (near_count < SIMPLE_NEAR_CONSISTENT_READINGS) {
    //         near_count++;
    //     }
    // } else {
    //     near_count = 0U;
    // }
    //
    // if (near_count >= SIMPLE_NEAR_CONSISTENT_READINGS) {
    //     near_count = 0U;
    //     fan_off();
    //     fan_lift_off();
    //     update_gyro_for_ms(500U);
    //     enter_state(STEERING_SIMPLE_CORNER_2);
    // } else {
    //     (void)update_gyro_controller();
    // }
}

static void update_leg_3(uint16_t distance_cm)
{
    //changeTargetAngle(sweep_for_distance(180, 240, 170, true, false));
    changeTargetAngle(0);
    fan_on();
    fan_lift_on();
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
        update_gyro_for_ms(500U);
        enter_state(STEERING_SIMPLE_CORNER_3);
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

static void moveto_SideWall2(void)
{
    while(1)
    {
        fan_on();
        fan_lift_on();
        update_gyro_for_ms(800);
        fan_off();
        fan_lift_off();
        update_gyro_for_ms(200);

        uint16_t distance_cm = 0U;
        if (sensorsUS_read_stable_distance(&distance_cm) != 0U &&
            distance_cm < 58U) {
            fan_off();
            fan_lift_off();
            return;
        }

    }

}
static void moveto_SideWall(void)
{
    while(1)
    {
        fan_on();
        fan_lift_on();
        update_gyro_for_ms(500);
        fan_off();
        fan_lift_off();
        update_gyro_for_ms(300);

        uint16_t distance_cm = 0U;
        if (sensorsUS_read_stable_distance(&distance_cm) != 0U &&
            distance_cm < 58U) {
            fan_off();
            fan_lift_off();
            return;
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
        enter_state(STEERING_SIMPLE_LEG_2);
        fan_on();
        fan_lift_on();
    }



}

static void update_corner_2(uint16_t distance_cm)
{
    (void)distance_cm;
    (void)changeTargetAngle(280);
    moveto_SideWall2();
    if (changeTargetAngle(SIMPLE_LEG_2_HEADING) == 0U) {
        near_count = 0U;
        enter_state(STEERING_SIMPLE_LEG_3);
        fan_on();
        fan_lift_on();
    }



}
static void update_corner_3(uint16_t distance_cm)
{
    (void)distance_cm;
    (void)changeTargetAngle(280);
    moveto_SideWall();
    if (changeTargetAngle(SIMPLE_LEG_2_HEADING) == 0U) {
        near_count = 0U;
        enter_state(STEERING_SIMPLE_LEG_4);
        fan_on();
        fan_lift_on();
    }



}

static void update_leg_4(uint16_t distance_cm)
{
    if (distance_cm == SIMPLE_US_NO_ECHO_CM) {
        fan_off();
        fan_lift_off();
        enter_state(STEERING_SIMPLE_COMPLETE);
        return;
    }

    changeTargetAngle(240);
    fan_on();
    fan_lift_on();
    update_gyro_for_ms(600U);
    changeTargetAngle(200);
    update_gyro_for_ms(500U);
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

#ifdef STEERING_SIMPLE_TEST_START_AT_LEG_2
    enter_state(STEERING_SIMPLE_LEG_2);
#elif defined(STEERING_SIMPLE_TEST_START_AT_LEG_4)
    enter_state(STEERING_SIMPLE_LEG_4);
#else
    enter_state(STEERING_SIMPLE_LEG_1);
#endif
    near_count = 0U;
    far_wall_count = 0U;
    previous_far_wall_distance_cm = 0U;
    return 0U;
}

uint16_t steering_simple_update(void)
{
    if (steering_simple_state == STEERING_SIMPLE_LEG_2) {
        changeTargetAngle(175);
        fan_on();
        fan_lift_on();
        if (!leg_2_warmup_complete) {
            update_gyro_for_ms(600U); 
            leg_2_warmup_complete = true;
        }
    } else if (steering_simple_state == STEERING_SIMPLE_LEG_4) {
        changeTargetAngle(200);
        fan_on();
        fan_lift_on();
        if (!leg_4_warmup_complete) {
            update_gyro_for_ms(300U);
            leg_4_warmup_complete = true;
        }
    }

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
    case STEERING_SIMPLE_CORNER_2:
        update_corner_2(distance_cm);
        break;
    case STEERING_SIMPLE_LEG_3:
        update_leg_3(distance_cm);
        break;
    case STEERING_SIMPLE_CORNER_3:
        update_corner_3(distance_cm);
        break;
    case STEERING_SIMPLE_LEG_4:
        update_leg_4(distance_cm);
        break;
    case STEERING_SIMPLE_COMPLETE:
        servo_setAngle(180);
        fan_on();
        fan_off();
        _delay_ms(9000U);
        return 0;
    default:
        fan_off();
        fan_lift_off();
        while(1)
        {
            _delay_ms(2000);
        }

    }

    return distance_cm;
}

steering_simple_state_t steering_simple_get_state(void)
{
    return steering_simple_state;
}
