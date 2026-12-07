/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - FSR Sensor Library

                   Implements periodic ADC sampling and
                   grip detection using hysteresis.
/----------------------------------------------------------------*/

#include "jediFSR.h"

// Global Variables
static uint16_t fsrValue = 0;         // Latest ADC value
static bool gripState = false;       // Current grip state
static uint32_t lastSampleTime = 0;  // Last sampling time


// FSR Initialization
void FSR_init(void)
{
    // Initialize ADC1 for the FSR sensor
    ADC_init(JEDI_FSR_PIN);

    // Initialize sensor variables
    fsrValue = 0;
    gripState = false;

    // Initialize sampling timer
    lastSampleTime = msTicks;
}


// Read Latest ADC Value
uint16_t FSR_read(void)
{
    return fsrValue;
}


// FSR Update and Grip Detection
bool FSR_update(void)
{
    uint32_t currentTime = msTicks;

    // Check sampling interval
    if ((currentTime - lastSampleTime) < SENSOR_PERIOD)
        return false;

    // Update sampling time
    lastSampleTime = currentTime;

    // Perform a single ADC conversion
    fsrValue = (uint16_t)ADC_read_poll();

    // Detect grip
    if (!gripState && fsrValue >= FSR_GRIP_THRESHOLD)
    {
        gripState = true;

        // Report a grip state change
        return true;
    }

    // Detect release
    if (gripState && fsrValue <= FSR_RELEASE_THRESHOLD)
    {
        gripState = false;

        // Report a grip state change
        return true;
    }

    // No grip state change
    return false;
}


// Check Grip State
bool FSR_isGripped(void)
{
    return gripState;
}