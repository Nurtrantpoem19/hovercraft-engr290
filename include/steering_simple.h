#ifndef STEERING_SIMPLE_H
#define STEERING_SIMPLE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    STEERING_SIMPLE_LEG_1,
    STEERING_SIMPLE_CORNER_1,
    STEERING_SIMPLE_LEG_2,
    STEERING_SIMPLE_CORNER_2,
    STEERING_SIMPLE_LEG_3,
    STEERING_SIMPLE_CORNER_3,
    STEERING_SIMPLE_LEG_4,
    STEERING_SIMPLE_COMPLETE
} steering_simple_state_t;

uint8_t steering_simple_init(void);
uint16_t steering_simple_update(void);
steering_simple_state_t steering_simple_get_state(void);
// Scans from the supplied servo angle; returns the matching angle or -1.
int16_t steering_simple_sweep_for_distance(uint16_t min_distance_cm,
                                           uint16_t max_distance_cm,
                                           int16_t start_servo_angle,
                                           bool right, bool fans);

#endif
