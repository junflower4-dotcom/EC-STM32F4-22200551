/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Sound Library

                   Controls sound effects using DFPlayer Mini
                   and USART communication.
/----------------------------------------------------------------*/

#ifndef JEDI_SOUND_H
#define JEDI_SOUND_H

// Include Libraries
#include "ecSTM32F4v2.h"
#include "jediCommon.h"
#include <stdint.h>
#include <stdbool.h>

// USART Configuration
#define SOUND_TX_PIN           PC_6
#define SOUND_RX_PIN           PC_7
#define SOUND_BAUDRATE         9600

// Sound Parameters
#define SOUND_DEFAULT_VOLUME   10
#define SOUND_MAX_VOLUME       30
#define SOUND_BOOT_TIME        1500    // Startup delay [ms]
#define SOUND_COMMAND_GAP      100     // Command interval [ms]
#define SOUND_TX_TIMEOUT       20      // USART timeout [ms]

// DFPlayer Commands
#define DFPLAYER_CMD_VOLUME    0x06
#define DFPLAYER_CMD_DEVICE    0x09
#define DFPLAYER_CMD_PLAY      0x12
#define DFPLAYER_CMD_STOP      0x16

#define DFPLAYER_DEVICE_SD     0x02

// Sound Effects
typedef enum
{
    SOUND_NONE = 0,
    SOUND_IGNITION,
    SOUND_DETECTION,
    SOUND_WEAK,
    SOUND_STRONG,
    SOUND_CLEAR

} Sound_t;

// Function Prototypes
bool Sound_init(void);

bool Sound_setVolume(uint8_t volume);
bool Sound_play(Sound_t sound);
void Sound_stop(void);
void Sound_update(void);

bool Sound_isReady(void);

#endif  // JEDI_SOUND_H