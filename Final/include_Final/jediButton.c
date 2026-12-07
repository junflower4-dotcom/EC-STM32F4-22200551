/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Push Button Library

                   Implements non-blocking switch debouncing
                   and power state control.
/----------------------------------------------------------------*/

#include "jediButton.h"

// Global Variables
static uint8_t rawState = HIGH;       // Raw button state
static uint8_t stableState = HIGH;    // Debounced button state

static uint32_t lastChangeTime = 0;   // Last input change time

static bool powerState = false;       // System power state

// Button Initialization
void Button_init(void)
{
    // Configure GPIO as input with internal pull-up
    GPIO_init(JEDI_BUTTON_PIN, INPUT);
    GPIO_pupd(JEDI_BUTTON_PIN, PU);

    // Read the initial button state
    rawState = GPIO_read(JEDI_BUTTON_PIN);
    stableState = rawState;

    // Initialize debounce timer
    lastChangeTime = msTicks;

    // Set initial power state to OFF
    powerState = false;
}

// Button Update and Debouncing
bool Button_update(void)
{
    // Read current button state and system time
    uint8_t currentState = GPIO_read(JEDI_BUTTON_PIN);
    uint32_t currentTime = msTicks;

    // Detect a change in the raw input state
    if (currentState != rawState)
    {
        rawState = currentState;

        // Restart debounce timer
        lastChangeTime = currentTime;
    }

    // Check whether the input has remained stable
    if ((currentTime - lastChangeTime) >= BUTTON_DEBOUNCE_TIME)
    {
        // Check for a confirmed state change
        if (stableState != rawState)
        {
            // Update the debounced state
            stableState = rawState;

            // Detect a confirmed button press
            if (stableState == LOW)
            {
                // Toggle the system power state
                powerState = !powerState;

                // Report a power state change
                return true;
            }
        }
    }

    // No power state change
    return false;
}


// Check Button State
bool Button_isPressed(void)
{
    // Active-low button
    return (stableState == LOW);
}


// Get System Power State
bool Button_getPower(void)
{
    return powerState;
}