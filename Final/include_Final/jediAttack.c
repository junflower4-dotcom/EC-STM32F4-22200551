/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Attack Detection Library

                   Implements peak detection, attack classification,
                   hysteresis, and cooldown control.
/----------------------------------------------------------------*/

#include "jediAttack.h"

// Attack States
typedef enum
{
    ATTACK_WAIT_REST = 0,
    ATTACK_READY,
    ATTACK_TRACKING

} AttackState_t;


// Global Variables
static AttackState_t attackState = ATTACK_WAIT_REST;

static float peakMagnitude = 0.0f;
static float lastPeak = 0.0f;

static uint32_t attackStartTime = 0;
static uint32_t lastAttackTime = 0;

static uint8_t restCount = 0;
static bool hasAttacked = false;


// Attack Initialization
void Attack_init(void)
{
    attackState = ATTACK_WAIT_REST;

    peakMagnitude = 0.0f;
    lastPeak = 0.0f;

    attackStartTime = 0;
    lastAttackTime = 0;

    restCount = 0;
    hasAttacked = false;
}


// Reset Current Attack
void Attack_reset(void)
{
    // Reset motion detection without clearing cooldown
    attackState = ATTACK_WAIT_REST;

    peakMagnitude = 0.0f;
    attackStartTime = 0;
    restCount = 0;
}


// Attack Detection and Classification
Attack_t Attack_update(float magnitude)
{
    uint32_t currentTime = msTicks;
    Attack_t result = NO_ATTACK;

    // Reject invalid sensor values
    if (!isfinite(magnitude) || magnitude < 0.0f)
    {
        Attack_reset();
        return NO_ATTACK;
    }

    switch (attackState)
    {
        case ATTACK_WAIT_REST:

            // Confirm stationary condition
            if (magnitude <= ATTACK_END_THRESHOLD)
            {
                if (restCount < ATTACK_REST_SAMPLES)
                    restCount++;
            }
            else
            {
                restCount = 0;
            }

            // Check rest condition and cooldown
            if (restCount >= ATTACK_REST_SAMPLES &&
                (!hasAttacked ||
                 (currentTime - lastAttackTime) >= ATTACK_COOLDOWN))
            {
                attackState = ATTACK_READY;
                restCount = 0;
            }

            break;


        case ATTACK_READY:

            // Detect the start of an attack
            if (magnitude >= ATTACK_START_THRESHOLD)
            {
                peakMagnitude = magnitude;
                attackStartTime = currentTime;

                restCount = 0;
                attackState = ATTACK_TRACKING;
            }

            break;


        case ATTACK_TRACKING:

            // Reject excessively long motions
            if ((currentTime - attackStartTime)
                >= ATTACK_MAX_DURATION)
            {
                Attack_reset();
                break;
            }

            // Update peak angular velocity
            if (magnitude > peakMagnitude)
            {
                peakMagnitude = magnitude;
            }

            // Detect the end of an attack
            if (magnitude <= ATTACK_END_THRESHOLD)
            {
                restCount++;
            }
            else
            {
                restCount = 0;
            }

            // Classify the completed attack
            if (restCount >= ATTACK_REST_SAMPLES)
            {
                if (peakMagnitude >= ATTACK_STRONG_THRESHOLD)
                {
                    result = STRONG_ATTACK;
                }
                else
                {
                    result = WEAK_ATTACK;
                }

                // Save completed attack information
                lastPeak = peakMagnitude;
                lastAttackTime = currentTime;
                hasAttacked = true;

                // Return to rest state
                Attack_reset();
            }

            break;


        default:

            Attack_reset();
            break;
    }

    return result;
}


// Get Last Completed Attack Peak
float Attack_getPeak(void)
{
    return lastPeak;
}


// Check Attack Tracking State
bool Attack_isTracking(void)
{
    return (attackState == ATTACK_TRACKING);
}