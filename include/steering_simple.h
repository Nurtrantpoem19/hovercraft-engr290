#ifndef STEERING_SIMPLE_H
#define STEERING_SIMPLE_H

#include <stdint.h>

typedef enum
{
    STEERING_SIMPLE_LEG_1,
    STEERING_SIMPLE_CORNER_1,
    STEERING_SIMPLE_LEG_2,
    STEERING_SIMPLE_CORNER_2,
    STEERING_SIMPLE_COMPLETE
} steering_simple_state_t;

uint8_t steering_simple_init(void);
uint16_t steering_simple_update(void);
steering_simple_state_t steering_simple_get_state(void);

#endif
