/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - FSR Sensor Library

                   Measures pressure using ADC and determines
                   the grip state of the lightsaber.
/----------------------------------------------------------------*/

#ifndef JEDI_FSR_H
#define JEDI_FSR_H

// Include Libraries
#include "ecSTM32F4v2.h"
#include "jediCommon.h"
#include <stdint.h>
#include <stdbool.h>

// Definitions
#define JEDI_FSR_PIN          PA_0
#define FSR_GRIP_THRESHOLD    2000
#define FSR_RELEASE_THRESHOLD 1500

// Function Prototypes
void FSR_init(void);

uint16_t FSR_read(void);
bool FSR_update(void);
bool FSR_isGripped(void);

#endif  // JEDI_FSR_H