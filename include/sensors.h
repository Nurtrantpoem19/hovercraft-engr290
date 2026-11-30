#include "adc.h"
#include <avr/io.h>

#ifndef SIDE_WALL_DISTANCE_CM
// Set to the measured wall-to-wall spacing; zero disables the check.
#define SIDE_WALL_DISTANCE_CM 0.0f
#endif

// in this section of code
// we will initialize PC0 to be an ADC pin
// switch the adc channel to 0
// start conversion
// read bit
//

uint16_t sensorsIR_raw_to_mv(uint16_t raw_adc);
uint16_t sensorsIR_read();
uint16_t sensorsIR_average();

void sensorsUS_init();
uint16_t sensorsUS_read();
uint16_t sensorsUS2_read(void);

// Angles are positive offsets from forward; sensor 2 is mirrored.
// Assumes walls run parallel to global X and sensor spacing is negligible.
uint8_t sensors_between_walls(float servo1_offset_deg, float servo2_offset_deg);
