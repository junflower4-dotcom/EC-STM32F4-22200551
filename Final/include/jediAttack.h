/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Attack Detection Library

                   Detects and classifies attack motions
                   using gyroscope measurements.
/----------------------------------------------------------------*/

#ifndef JEDI_ATTACK_H
#define JEDI_ATTACK_H

// Include Libraries
#include "ecSTM32F4v2.h"
#include "jediCommon.h"
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

// Attack Thresholds
#define ATTACK_START_THRESHOLD     100.0f
#define ATTACK_END_THRESHOLD        60.0f
#define ATTACK_STRONG_THRESHOLD    250.0f

// Attack Parameters
#define ATTACK_REST_SAMPLES         3
#define ATTACK_MAX_DURATION         1000    // Maximum duration [ms]

// Function Prototypes
void Attack_init(void);
void Attack_reset(void);

Attack_t Attack_update(float magnitude);

float Attack_getPeak(void);
bool Attack_isTracking(void);

#endif  // JEDI_ATTACK_H