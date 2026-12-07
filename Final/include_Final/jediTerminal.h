/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Terminal Library

                   Displays game information and battle results
                   through Bluetooth serial communication.
/----------------------------------------------------------------*/

#ifndef JEDI_TERMINAL_H
#define JEDI_TERMINAL_H

// Include Libraries
#include "ecSTM32F4v2.h"
#include "jediCommon.h"
#include "jediGame.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

// USART Configuration
#define TERMINAL_TX_PIN        PC_6
#define TERMINAL_RX_PIN        PC_7
#define TERMINAL_BAUDRATE      BT_BAUDRATE

// Buffer Parameters
#define TERMINAL_BUFFER_SIZE   2048
#define TERMINAL_MESSAGE_SIZE  384
#define TERMINAL_HP_BAR_SIZE   10

// Function Prototypes
void Terminal_init(void);
void Terminal_update(void);

bool Terminal_write(const char *message);

void Terminal_showMode(Mode_t mode);
void Terminal_showHit(Attack_t attack, uint32_t damage,
                      uint32_t hp);
void Terminal_showClear(GameStats_t stats);

uint32_t Terminal_getDropped(void);

#endif  // JEDI_TERMINAL_H