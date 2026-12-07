/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Push Button Library

                   Implements button debouncing and
                   power state toggle.
/----------------------------------------------------------------*/


#ifndef JEDI_BUTTON_H
#define JEDI_BUTTON_H

#include "ecSTM32F4v2.h"
#include "jediCommon.h"
#include <stdint.h>
#include <stdbool.h>

// JEDI_BUTTON_PIN
#define JEDI_BUTTON_PIN       PB_12
#define BUTTON_DEBOUNCE_TIME  50      // Debounce time [ms]

// Function Prototypes
void Button_init(void);

bool Button_update(void);
bool Button_isPressed(void);
bool Button_getPower(void);

#endif  // JEDI_BUTTON_H