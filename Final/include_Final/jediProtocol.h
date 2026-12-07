/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Communication Protocol

                   Provides message-based USART communication
                   between MCU1 and MCU2.
/----------------------------------------------------------------*/

#ifndef JEDI_PROTOCOL_H
#define JEDI_PROTOCOL_H

#include "ecSTM32F4v2.h"
#include "jediCommon.h"
#include <stdint.h>
#include <string.h>

#define PROTOCOL_MAX_LEN        64
#define PROTOCOL_QUEUE_SIZE     4

// Initialization
void Protocol_init(void);

// Transmission
void Protocol_send(const char *message);

// Reception
void Protocol_receiveByte(uint8_t data);
uint8_t Protocol_read(char *message);

// Error handling
void Protocol_rxError(void);

#endif