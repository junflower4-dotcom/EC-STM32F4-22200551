/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Common Definitions

                   Defines common data types, game parameters,
                   timing parameters, and communication settings
                   shared by MCU1 and MCU2.
/----------------------------------------------------------------*/

#ifndef JEDI_COMMON_H
#define JEDI_COMMON_H

#include <stdint.h>
#include <stdbool.h>

// Game Mode //
typedef enum 
{
    MODE_OFF = 0,
    MODE_READY,
    MODE_PLAY,
    MODE_DETECTION,
    MODE_BATTLE,
    MODE_CLEAR

} Mode_t;

// Attack Type //
typedef enum 
{
    NO_ATTACK = 0,
    WEAK_ATTACK,
    STRONG_ATTACK

} Attack_t;

// Game Parameters //
#define MAX_HP              10000

#define WEAK_DAMAGE         1000
#define STRONG_DAMAGE       2000

// Time Parameters [ms] //
#define DETECTION_TIME      2000
#define CLEAR_TIME          3000
#define LED_BLINK_TIME      250
#define ATTACK_COOLDOWN     300
#define SENSOR_PERIOD       10

// Communication Parameters //
#define MCU_BAUDRATE        115200      // MCU1 <-> MCU2
#define BT_BAUDRATE         9600        // MCU2 <-> PC

#endif