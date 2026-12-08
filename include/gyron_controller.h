#ifndef GYRON_CONTROLLER_H
#define GYRON_CONTROLLER_H

#include <stdint.h>

uint8_t gyro_controller_init(void);
uint8_t gyro_controller_update(float elapsed_seconds);
// Set an absolute heading target in degrees (0..359), with gyro correction.
// Returns 0 on success, 1 if the requested heading is outside that range.
uint8_t changeTargetAngle(int16_t target_angle);

#endif
