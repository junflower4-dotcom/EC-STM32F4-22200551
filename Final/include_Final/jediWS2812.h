/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - WS2812 LED Library

                   Controls addressable RGB LEDs using
                   timer-based PWM and DMA.
/----------------------------------------------------------------*/

#ifndef JEDI_WS2812_H
#define JEDI_WS2812_H

// Include Libraries
#include "ecSTM32F4v2.h"
#include "jediCommon.h"
#include <stdint.h>
#include <stdbool.h>

// Pin and LED Definitions
#define WS2812_PIN             PB_6
#define WS2812_LED_COUNT       144
#define WS2812_BITS_PER_LED    24
#define WS2812_BRIGHTNESS      32

// PWM Parameters
#define WS2812_PSC             0
#define WS2812_ARR             104
#define WS2812_BIT_0           30
#define WS2812_BIT_1           56

// Buffer Parameters
#define WS2812_RESET_SLOTS     320
#define WS2812_DATA_SIZE       (WS2812_LED_COUNT * WS2812_BITS_PER_LED)
#define WS2812_BUFFER_SIZE     (WS2812_DATA_SIZE + WS2812_RESET_SLOTS)

// Timing Parameters
#define WS2812_DMA_TIMEOUT     20      // Transfer timeout [ms]
#define WS2812_RESET_TIME      1       // Recovery interval [ms]

// Function Prototypes
bool WS2812_init(void);

void WS2812_update(Mode_t mode);

bool WS2812_isBusy(void);
bool WS2812_isReady(void);

#endif  // JEDI_WS2812_H