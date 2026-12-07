/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Ultrasonic Sensor Library

                   Implements trigger generation, echo capture,
                   distance calculation, and timeout handling.
/----------------------------------------------------------------*/

#include "jediUltrasonic.h"

// Measurement States
typedef enum
{
    US_IDLE = 0,
    US_WAIT_RISE,
    US_WAIT_FALL,
    US_COMPLETE,
    US_ERROR

} UltrasonicState_t;


// Global Variables
static volatile UltrasonicState_t usState = US_IDLE;

static volatile uint32_t riseTime = 0;    // Rising edge timestamp
static volatile uint32_t fallTime = 0;    // Falling edge timestamp
static volatile uint32_t echoTime = 0;    // Echo pulse width [us]

static uint32_t lastTriggerTime = 0;     // Last trigger time [ms]

static float distanceCm = 0.0f;          // Latest distance [cm]
static bool validDistance = false;      // Measurement validity


// Ultrasonic Initialization
void Ultrasonic_init(void)
{
    // Save and disable interrupts
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    // Configure trigger pin as output
    GPIO_init(ULTRASONIC_TRIG_PIN, OUTPUT);
    GPIO_otype(ULTRASONIC_TRIG_PIN, PUSH_PULL);
    GPIO_ospeed(ULTRASONIC_TRIG_PIN, HIGH_SPEED);
    GPIO_pupd(ULTRASONIC_TRIG_PIN, NO_PUPD);

    // Set trigger output to LOW
    GPIO_write(ULTRASONIC_TRIG_PIN, LOW);

    // Configure IC1 for rising edge
    ICAP_init(ULTRASONIC_ECHO_PIN, IC_RISE);

    // Configure IC2 for falling edge on the same input
    ICAP_ICn_init(ULTRASONIC_ECHO_PIN, IC_FALL, IC_2);

    // Set timer tick to 1 us
    ICAP_tick(ULTRASONIC_ECHO_PIN, 1);

    // Disable unnecessary timer update interrupt
    TIM_UI_disable(TIM2);

    // Enable capture interrupts
    TIM2->DIER |= TIM_DIER_CC1IE | TIM_DIER_CC2IE;

    // Clear timer interrupt flags
    TIM2->SR = 0;

    // Configure NVIC
    NVIC_SetPriority(TIM2_IRQn, 2);
    NVIC_ClearPendingIRQ(TIM2_IRQn);
    NVIC_EnableIRQ(TIM2_IRQn);

    // Initialize measurement variables
    usState = US_IDLE;

    riseTime = 0;
    fallTime = 0;
    echoTime = 0;

    distanceCm = 0.0f;
    validDistance = false;

    // Allow the first measurement immediately
    lastTriggerTime = msTicks - ULTRASONIC_PERIOD;

    // Restore interrupts
    __set_PRIMASK(primask);
}


// Generate Trigger Pulse
bool Ultrasonic_trigger(void)
{
    uint32_t currentTime = msTicks;

    // Check measurement state
    if (usState != US_IDLE)
        return false;

    // Check minimum measurement interval
    if ((currentTime - lastTriggerTime) < ULTRASONIC_PERIOD)
        return false;

    lastTriggerTime = currentTime;

    // Protect measurement initialization
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    // Check whether echo is still HIGH
    if (GPIO_read(ULTRASONIC_ECHO_PIN) == HIGH)
    {
        usState = US_ERROR;

        __set_PRIMASK(primask);
        return false;
    }

    // Clear previous capture flags
    TIM2->SR = 0;

    // Wait for the rising edge
    usState = US_WAIT_RISE;

    __set_PRIMASK(primask);

    // Generate a trigger pulse of at least 10 us
    GPIO_write(ULTRASONIC_TRIG_PIN, HIGH);

    uint32_t startCount = TIM2->CNT;

    while ((uint32_t)(TIM2->CNT - startCount)
           < ULTRASONIC_TRIG_TIME);

    GPIO_write(ULTRASONIC_TRIG_PIN, LOW);

    return true;
}


// Update Distance Measurement
bool Ultrasonic_update(void)
{
    uint32_t currentTime = msTicks;
    uint32_t pulseWidth = 0;

    // Protect shared measurement variables
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    // Check echo timeout
    if ((usState == US_WAIT_RISE ||
         usState == US_WAIT_FALL) &&
        ((currentTime - lastTriggerTime) >= ULTRASONIC_TIMEOUT))
    {
        usState = US_ERROR;
    }

    // Copy the current measurement state
    UltrasonicState_t result = usState;

    // Retrieve completed measurement
    if (result == US_COMPLETE)
    {
        pulseWidth = echoTime;
        usState = US_IDLE;
    }
    else if (result == US_ERROR)
    {
        usState = US_IDLE;
    }

    __set_PRIMASK(primask);

    // Calculate distance from echo pulse width
    if (result == US_COMPLETE)
    {
        distanceCm = pulseWidth * SOUND_SPEED_CM_US / 2.0f;

        // Validate measurement range
        validDistance =
            (distanceCm >= ULTRASONIC_MIN_DIST &&
             distanceCm <= ULTRASONIC_MAX_DIST);

        if (!validDistance)
            distanceCm = 0.0f;

        return true;
    }

    // Handle invalid or missing echo
    if (result == US_ERROR)
    {
        distanceCm = 0.0f;
        validDistance = false;

        return true;
    }

    // Start the next measurement when ready
    Ultrasonic_trigger();

    return false;
}


// Get Latest Distance
float Ultrasonic_getDistance(void)
{
    return distanceCm;
}


// Check Measurement Validity
bool Ultrasonic_isValid(void)
{
    return validDistance;
}


// TIM2 Input Capture Interrupt Handler
void TIM2_IRQHandler(void)
{
    // Read timer status register
    uint32_t status = TIM2->SR;

    uint32_t capturedRise = 0;
    uint32_t capturedFall = 0;

    // Read rising edge capture
    if (status & TIM_SR_CC1IF)
    {
        capturedRise = ICAP_read(ULTRASONIC_ECHO_PIN, IC_1);
    }

    // Read falling edge capture
    if (status & TIM_SR_CC2IF)
    {
        capturedFall = ICAP_read(ULTRASONIC_ECHO_PIN, IC_2);
    }

    // Check capture overflow
    if ((status | TIM2->SR) & (TIM_SR_CC1OF | TIM_SR_CC2OF))
    {
        // Clear overcapture flags
        TIM2->SR = ~(TIM_SR_CC1OF | TIM_SR_CC2OF);

        if (usState == US_WAIT_RISE ||
            usState == US_WAIT_FALL)
        {
            usState = US_ERROR;
        }

        return;
    }

    // Process rising edge
    if (status & TIM_SR_CC1IF)
    {
        if (usState == US_WAIT_RISE)
        {
            riseTime = capturedRise;
            usState = US_WAIT_FALL;
        }
        else if (usState == US_WAIT_FALL)
        {
            usState = US_ERROR;
        }
    }

    // Process falling edge
    if (status & TIM_SR_CC2IF)
    {
        if (usState == US_WAIT_FALL)
        {
            fallTime = capturedFall;

            // Calculate echo pulse width
            echoTime = (uint32_t)(fallTime - riseTime);

            // Report measurement completion
            usState = US_COMPLETE;
        }
        else if (usState == US_WAIT_RISE)
        {
            usState = US_ERROR;
        }
    }
}