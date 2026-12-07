/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Game Control Library

                   Manages game states, enemy detection,
                   damage calculation, and battle results.
/----------------------------------------------------------------*/

#ifndef JEDI_GAME_H
#define JEDI_GAME_H

// Include Libraries
#include "ecSTM32F4v2.h"
#include "jediCommon.h"
#include <stdint.h>
#include <stdbool.h>

// Enemy Detection Parameters
#define ENEMY_DETECT_DISTANCE    50.0f   // Detection distance [cm]
#define ENEMY_RESET_DISTANCE     60.0f   // Rearm distance [cm]
#define ENEMY_DETECT_COUNT       3       // Consecutive detections

// Game Statistics
typedef struct
{
    uint32_t enemyHP;
    uint32_t weakHits;
    uint32_t strongHits;
    uint32_t battleTime;
    uint32_t score;

} GameStats_t;

// Function Prototypes
void Game_init(void);
void Game_update(void);

// Input State Control
void Game_setPower(bool power);
void Game_setGrip(bool grip);

// Enemy Detection
void Game_onDistance(float distance, bool valid);

// Attack Processing
uint32_t Game_attack(Attack_t attack);

// Game Information
Mode_t Game_getMode(void);
uint32_t Game_getHP(void);
GameStats_t Game_getStats(void);

const char *Game_getModeName(void);

#endif  // JEDI_GAME_H