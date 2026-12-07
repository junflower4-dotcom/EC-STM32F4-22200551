/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Vibration Motor Library

                   Controls vibration motors using DRV8833
                   and timer-based PWM.
/----------------------------------------------------------------*/

#ifndef JEDI_MOTOR_H
#define JEDI_MOTOR_H

// Include Libraries
#include "ecSTM32F4v2.h"
#include "jediCommon.h"
#include <stdint.h>
#include <stdbool.h>

// Pin Definitions
#define MOTOR_PWM_PIN           PA_6
#define MOTOR_DIR_PIN           PB_5
#define MOTOR_SLEEP_PIN         PB_4

// PWM Parameters
#define MOTOR_PWM_PERIOD        50      // PWM period [us]

// Weak Attack Feedback
#define MOTOR_WEAK_DUTY         0.7f
#define MOTOR_WEAK_TIME         100     // Duration [ms]

// Strong Attack Feedback
#define MOTOR_STRONG_DUTY       1.0f
#define MOTOR_STRONG_TIME       200     // Duration [ms]

// Enemy Detection Feedback
#define MOTOR_DETECTION_DUTY    1.0f
#define MOTOR_DETECTION_TIME    DETECTION_TIME

// Function Prototypes
void Motor_init(void);

void Motor_start(float duty, uint32_t duration);
void Motor_stop(void);
void Motor_update(void);

bool Motor_isRunning(void);

#endif  // JEDI_MOTOR_H