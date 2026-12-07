/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - MPU6050 Sensor Library

                   Implements I2C register access, gyroscope
                   measurements, and offset compensation.
/----------------------------------------------------------------*/

#include "jediMPU6050.h"

// Global Variables
static GyroData_t gyroOffset = {0.0f, 0.0f, 0.0f};


// Write MPU6050 Register
bool MPU6050_writeReg(uint8_t reg, uint8_t data)
{
    return (I2C1_writeReg(MPU6050_ADDR, reg, data) == 0);
}


// Read MPU6050 Registers
bool MPU6050_readReg(uint8_t reg, uint8_t *buf, uint32_t len)
{
    return (I2C1_readReg(MPU6050_ADDR, reg, buf, len) == 0);
}


// MPU6050 Initialization
bool MPU6050_init(void)
{
    uint8_t deviceID = 0;

    // Initialize I2C1
    I2C1_init();

    // Wait for sensor stabilization
    delay_ms(100);

    // Check device identity
    if (!MPU6050_readReg(MPU6050_WHO_AM_I, &deviceID, 1))
        return false;

    if (deviceID != 0x68)
        return false;

    // Wake up the sensor and select PLL clock
    if (!MPU6050_writeReg(MPU6050_PWR_MGMT_1, 0x01))
        return false;

    delay_ms(100);

    // Enable all sensor axes
    if (!MPU6050_writeReg(MPU6050_PWR_MGMT_2, 0x00))
        return false;

    // Configure digital low-pass filter
    if (!MPU6050_writeReg(MPU6050_CONFIG, 0x03))
        return false;

    // Set sampling rate to 100 Hz
    if (!MPU6050_writeReg(MPU6050_SMPLRT_DIV, 0x09))
        return false;

    // Set gyroscope range to +/- 500 deg/s
    if (!MPU6050_writeReg(MPU6050_GYRO_CONFIG, 0x08))
        return false;

    // Reset gyroscope offsets
    gyroOffset.x = 0.0f;
    gyroOffset.y = 0.0f;
    gyroOffset.z = 0.0f;

    // Wait for sensor output stabilization
    delay_ms(100);

    return true;
}


// Read Uncalibrated Gyroscope Data
static bool MPU6050_readRaw(GyroData_t *gyro)
{
    uint8_t data[6];

    int16_t rawX;
    int16_t rawY;
    int16_t rawZ;

    // Read six consecutive gyroscope registers
    if (!MPU6050_readReg(MPU6050_GYRO_XOUT_H, data, 6))
        return false;

    // Combine high and low bytes
    rawX = (int16_t)(((uint16_t)data[0] << 8) | data[1]);
    rawY = (int16_t)(((uint16_t)data[2] << 8) | data[3]);
    rawZ = (int16_t)(((uint16_t)data[4] << 8) | data[5]);

    // Convert raw values to angular velocity
    gyro->x = rawX / GYRO_SENSITIVITY;
    gyro->y = rawY / GYRO_SENSITIVITY;
    gyro->z = rawZ / GYRO_SENSITIVITY;

    return true;
}


// Read Calibrated Gyroscope Data
bool MPU6050_readGyro(GyroData_t *gyro)
{
    if (gyro == NULL)
        return false;

    // Read uncalibrated sensor values
    if (!MPU6050_readRaw(gyro))
        return false;

    // Apply offset compensation
    gyro->x -= gyroOffset.x;
    gyro->y -= gyroOffset.y;
    gyro->z -= gyroOffset.z;

    return true;
}


// Gyroscope Calibration
bool MPU6050_calibrate(void)
{
    GyroData_t gyro;
    GyroData_t sum = {0.0f, 0.0f, 0.0f};

    // Keep the sensor stationary during calibration
    for (uint32_t i = 0; i < GYRO_CAL_SAMPLES; i++)
    {
        // Read uncalibrated sensor values
        if (!MPU6050_readRaw(&gyro))
            return false;

        // Accumulate gyroscope measurements
        sum.x += gyro.x;
        sum.y += gyro.y;
        sum.z += gyro.z;

        delay_ms(GYRO_CAL_DELAY);
    }

    // Calculate average gyroscope offsets
    gyroOffset.x = sum.x / GYRO_CAL_SAMPLES;
    gyroOffset.y = sum.y / GYRO_CAL_SAMPLES;
    gyroOffset.z = sum.z / GYRO_CAL_SAMPLES;

    return true;
}


// Calculate Angular Velocity Magnitude
float MPU6050_getMagnitude(GyroData_t gyro)
{
    return sqrtf(gyro.x * gyro.x +
                 gyro.y * gyro.y +
                 gyro.z * gyro.z);
}