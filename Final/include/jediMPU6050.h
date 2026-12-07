/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - MPU6050 Sensor Library

                   Implements gyroscope initialization,
                   angular velocity measurement, and calibration.
/----------------------------------------------------------------*/

#ifndef JEDI_MPU6050_H
#define JEDI_MPU6050_H

// Include Libraries
#include "ecSTM32F4v2.h"
#include "jediCommon.h"
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

// Device Address
#define MPU6050_ADDR           0x68

// Register Addresses
#define MPU6050_SMPLRT_DIV     0x19
#define MPU6050_CONFIG         0x1A
#define MPU6050_GYRO_CONFIG    0x1B

#define MPU6050_GYRO_XOUT_H    0x43
#define MPU6050_GYRO_XOUT_L    0x44
#define MPU6050_GYRO_YOUT_H    0x45
#define MPU6050_GYRO_YOUT_L    0x46
#define MPU6050_GYRO_ZOUT_H    0x47
#define MPU6050_GYRO_ZOUT_L    0x48

#define MPU6050_PWR_MGMT_1     0x6B
#define MPU6050_PWR_MGMT_2     0x6C
#define MPU6050_WHO_AM_I       0x75

// Sensor Parameters
#define GYRO_SENSITIVITY       65.5f   // LSB/(deg/s)
#define GYRO_CAL_SAMPLES       100
#define GYRO_CAL_DELAY         10      // Calibration interval [ms]

// Gyroscope Data Structure
typedef struct
{
    float x;       // X-axis angular velocity [deg/s]
    float y;       // Y-axis angular velocity [deg/s]
    float z;       // Z-axis angular velocity [deg/s]

} GyroData_t;

// Function Prototypes
bool MPU6050_init(void);

bool MPU6050_writeReg(uint8_t reg, uint8_t data);
bool MPU6050_readReg(uint8_t reg, uint8_t *buf, uint32_t len);

bool MPU6050_readGyro(GyroData_t *gyro);
bool MPU6050_calibrate(void);

float MPU6050_getMagnitude(GyroData_t gyro);

#endif  // JEDI_MPU6050_H