/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Ultrasonic Sensor Library

                   Measures distance using HC-SR04 and
                   Timer Input Capture.
/----------------------------------------------------------------*/

#ifndef JEDI_ULTRASONIC_H
#define JEDI_ULTRASONIC_H

// Include Libraries
#include "ecSTM32F4v2.h"
#include "jediCommon.h"
#include <stdint.h>
#include <stdbool.h>

// Pin Definitions
#define ULTRASONIC_TRIG_PIN    PB_12
#define ULTRASONIC_ECHO_PIN    PA_0

// Timing Parameters
#define ULTRASONIC_PERIOD      60       // Sampling period [ms]
#define ULTRASONIC_TIMEOUT     40       // Echo timeout [ms]
#define ULTRASONIC_TRIG_TIME   10       // Trigger pulse [us]

// Distance Parameters
#define ULTRASONIC_MIN_DIST    2.0f     // Minimum distance [cm]
#define ULTRASONIC_MAX_DIST    400.0f   // Maximum distance [cm]
#define SOUND_SPEED_CM_US      0.0343f  // Sound speed [cm/us]

// Function Prototypes
void Ultrasonic_init(void);

bool Ultrasonic_trigger(void);
bool Ultrasonic_update(void);

float Ultrasonic_getDistance(void);
bool Ultrasonic_isValid(void);

#endif  // JEDI_ULTRASONIC_H