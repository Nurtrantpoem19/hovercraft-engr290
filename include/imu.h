#ifndef IMU_H
#define IMU_H

#include <stdint.h>
#include <math.h>
// MPU6050 Default Address
#define MPU_ADDR 0x68
//---------------------------------------------------------------
// Registers
#define SMPRT_DIV 0x19 // Sample Rate Divider
#define CONFIG 0x1A // Configuration
#define GYRO_CONFIG 0x1B // Gyroscope Configuration
#define ACCEL_CONFIG 0x1C // Acceleromter Configuration
#define ACCEL_XOUT_H 0x3B // Accelerometer Measurement - X, High
#define ACCEL_XOUT_L 0x3C // Accelerometer Measurement - X, Low
#define ACCEL_YOUT_H 0x3D // Accelerometer Measurement - Y, High
#define ACCEL_YOUT_L 0x3E // Accelerometer Measurement - Y, Low
#define ACCEL_ZOUT_H 0x3F // Accelerometer Measurement - Z, High
#define ACCEL_ZOUT_L 0x40 // Accelerometer Measurement - Z, Low
#define GYRO_XOUT_H 0x43 // Gyroscope Measurement - X, High
#define GYRO_XOUT_L 0x44 // Gyroscope Measurement - X, Low
#define GYRO_YOUT_H 0x45 // Gyroscope Measurement - Y, High
#define GYRO_YOUT_L 0x46 // Gyroscope Measurement - Y, Low
#define GYRO_ZOUT_H 0x47 // Gyroscope Measurement - Z, High
#define GYRO_ZOUT_L 0x48 // Gyroscope Measurement - Z, Low
#define PWR_MGMT_1 0x6B // Power Management 1
#define WHO_AM_I 0x75 // Who Am I (Should return 0x68)

//---------------------------------------------------------------
// Register Bits
// ===GYRO_CONFIG===
#define FS_SEL 3 // [1:0]
// ===ACCEL_CONFIG===
#define AFS_SEL 3 // [1:0]
// ===PWR_MGMT_1===
#define CLKSEL 0 // 0 = Internal 8MHz oscillator, 1 = PLL with X axis gyroscope reference
#define SLEEP 6 // 0 = awake, 1 = sleep

//---------------------------------------------------------------
// Constants
#define PI 3.14159265f
#define RAD_TO_DEG (180.f / PI)

//---------------------------------------------------------------
// Structs
typedef struct { // x y z
    int16_t x;
    int16_t y;
    int16_t z;
} vector3_int16_t;
typedef struct { // x y z (float)
    float x;
    float y;
    float z;
} vector3_t;
typedef struct { // yaw pitch roll
    float yaw;
    float pitch;
    float roll;
} rotation_t;

typedef enum {
    BODY_DIRECTION_NORTH,
    BODY_DIRECTION_NORTHEAST,
    BODY_DIRECTION_EAST,
    BODY_DIRECTION_SOUTHEAST,
    BODY_DIRECTION_SOUTH,
    BODY_DIRECTION_SOUTHWEST,
    BODY_DIRECTION_WEST,
    BODY_DIRECTION_NORTHWEST
} body_direction_t;
//---------------------------------------------------------------
// Global variables
extern vector3_t accel;
extern vector3_t gyro;
extern vector3_t position;
extern rotation_t rotation;
// Assumes yaw 0 is north and positive yaw rotates clockwise.
extern body_direction_t body_direction;
//---------------------------------------------------------------
// Prototypes
uint8_t imu_init(void);
uint8_t imu_read(void);
uint8_t gyro_set_FS(uint8_t fs_sel);
uint8_t accel_set_FS(uint8_t afs_sel);
void convert_accel_raw(void);
void convert_gyro_raw(void);
void imu_calibrate(void);
void rotation_update(float elapsed_seconds);
void imu_update_body_direction(void);
// Call after imu_read() and convert_accel_raw(); threshold is acceleration change in g.
uint8_t imu_impact_detected(float threshold_g);
void imu_impact_reset(void);

#endif
