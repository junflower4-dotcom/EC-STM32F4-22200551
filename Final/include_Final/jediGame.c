/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Game Control Library

                   Implements game FSM, enemy detection,
                   attack processing, and score management.
/----------------------------------------------------------------*/

#include "jediGame.h"

// Global Variables
static Mode_t gameMode = MODE_OFF;

static bool powerState = false;
static bool gripState = false;

static bool enemyArmed = true;
static uint8_t detectCount = 0;

static uint32_t modeStartTime = 0;
static uint32_t battleStartTime = 0;

static GameStats_t gameStats;


// Reset Game Statistics
static void Game_resetRound(void)
{
    gameStats.enemyHP = MAX_HP;
    gameStats.weakHits = 0;
    gameStats.strongHits = 0;
    gameStats.battleTime = 0;
    gameStats.score = 0;

    battleStartTime = 0;
    detectCount = 0;
}


// Change Game Mode
static void Game_setMode(Mode_t mode)
{
    if (gameMode == mode)
        return;

    gameMode = mode;
    modeStartTime = msTicks;
    detectCount = 0;
}


// Game Initialization
void Game_init(void)
{
    gameMode = MODE_OFF;

    powerState = false;
    gripState = false;

    enemyArmed = true;
    detectCount = 0;

    modeStartTime = msTicks;

    Game_resetRound();
}


// Update Power State
void Game_setPower(bool power)
{
    if (powerState == power)
        return;

    powerState = power;

    // Turn off the system
    if (!powerState)
    {
        Game_resetRound();

        enemyArmed = true;

        Game_setMode(MODE_OFF);
    }

    // Turn on the system
    else
    {
        if (gripState)
            Game_setMode(MODE_PLAY);
        else
            Game_setMode(MODE_READY);
    }
}


// Update Grip State
void Game_setGrip(bool grip)
{
    if (gripState == grip)
        return;

    gripState = grip;

    // Ignore mode changes while powered off
    if (!powerState)
        return;

    // Cancel the current round on grip release
    if (!gripState)
    {
        Game_resetRound();
        Game_setMode(MODE_READY);
    }

    // Enter play mode when the lightsaber is gripped
    else if (gameMode == MODE_READY)
    {
        Game_setMode(MODE_PLAY);
    }
}


// Enemy Detection
void Game_onDistance(float distance, bool valid)
{
    // Detect enemies only in play mode
    if (gameMode != MODE_PLAY)
        return;

    // Reject invalid distance measurements
    if (!valid || !(distance > 0.0f))
    {
        detectCount = 0;
        return;
    }

    // Rearm enemy detection after the object moves away
    if (distance > ENEMY_RESET_DISTANCE)
    {
        enemyArmed = true;
        detectCount = 0;

        return;
    }

    // Wait until enemy detection is rearmed
    if (!enemyArmed)
        return;

    // Check consecutive close-range measurements
    if (distance <= ENEMY_DETECT_DISTANCE)
    {
        if (detectCount < ENEMY_DETECT_COUNT)
            detectCount++;
    }
    else
    {
        detectCount = 0;
    }

    // Start a new encounter
    if (detectCount >= ENEMY_DETECT_COUNT)
    {
        enemyArmed = false;

        Game_resetRound();
        Game_setMode(MODE_DETECTION);
    }
}


// Attack Processing
uint32_t Game_attack(Attack_t attack)
{
    uint32_t damage = 0;
    uint32_t actualDamage = 0;

    // Accept attacks only during battle
    if (gameMode != MODE_BATTLE ||
        !powerState || !gripState)
    {
        return 0;
    }

    // Determine attack damage
    switch (attack)
    {
        case WEAK_ATTACK:

            damage = WEAK_DAMAGE;
            gameStats.weakHits++;
            break;

        case STRONG_ATTACK:

            damage = STRONG_DAMAGE;
            gameStats.strongHits++;
            break;

        default:

            return 0;
    }

    // Limit damage to the remaining HP
    actualDamage = damage;

    if (actualDamage > gameStats.enemyHP)
        actualDamage = gameStats.enemyHP;

    // Update enemy HP and score
    gameStats.enemyHP -= actualDamage;
    gameStats.score += actualDamage;

    // Check victory condition
    if (gameStats.enemyHP == 0)
    {
        gameStats.battleTime = msTicks - battleStartTime;

        Game_setMode(MODE_CLEAR);
    }

    // Return nominal attack damage
    return damage;
}


// Game FSM Update
void Game_update(void)
{
    uint32_t currentTime = msTicks;

    switch (gameMode)
    {
        case MODE_OFF:
        case MODE_READY:
        case MODE_PLAY:

            break;


        case MODE_DETECTION:

            // Start battle after the detection interval
            if ((currentTime - modeStartTime)
                >= DETECTION_TIME)
            {
                battleStartTime = currentTime;

                Game_setMode(MODE_BATTLE);
            }

            break;


        case MODE_BATTLE:

            // Update elapsed battle time
            gameStats.battleTime =
                currentTime - battleStartTime;

            break;


        case MODE_CLEAR:

            // Return to play mode after victory
            if ((currentTime - modeStartTime)
                >= CLEAR_TIME)
            {
                Game_setMode(MODE_PLAY);
            }

            break;


        default:

            Game_setPower(false);
            Game_setMode(MODE_OFF);
            break;
    }
}


// Get Current Game Mode
Mode_t Game_getMode(void)
{
    return gameMode;
}


// Get Remaining Enemy HP
uint32_t Game_getHP(void)
{
    return gameStats.enemyHP;
}


// Get Game Statistics
GameStats_t Game_getStats(void)
{
    GameStats_t stats = gameStats;

    // Return the current battle time
    if (gameMode == MODE_BATTLE)
    {
        stats.battleTime = msTicks - battleStartTime;
    }

    return stats;
}


// Get Game Mode Name
const char *Game_getModeName(void)
{
    switch (gameMode)
    {
        case MODE_OFF:
            return "OFF";

        case MODE_READY:
            return "READY";

        case MODE_PLAY:
            return "PLAY";

        case MODE_DETECTION:
            return "DETECTION";

        case MODE_BATTLE:
            return "BATTLE";

        case MODE_CLEAR:
            return "CLEAR";

        default:
            return "OFF";
    }
}