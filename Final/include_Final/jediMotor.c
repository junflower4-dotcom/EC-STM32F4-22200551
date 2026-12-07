/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Vibration Motor Library

                   Implements PWM motor control and
                   non-blocking vibration timing.
/----------------------------------------------------------------*/

#include "jediMotor.h"

// Global Variables
static bool motorRunning = false;       // Motor operating state

static uint32_t motorStartTime = 0;     // Motor start time [ms]
static uint32_t motorDuration = 0;      // Vibration duration [ms]


// Motor Initialization
void Motor_init(void)
{
    // Keep the motor driver disabled during initialization
    GPIO_init(MOTOR_SLEEP_PIN, INPUT);
    GPIO_write(MOTOR_SLEEP_PIN, LOW);
    GPIO_mode(MOTOR_SLEEP_PIN, OUTPUT);
    GPIO_otype(MOTOR_SLEEP_PIN, PUSH_PULL);

    // Configure direction pin
    GPIO_init(MOTOR_DIR_PIN, INPUT);
    GPIO_write(MOTOR_DIR_PIN, LOW);
    GPIO_mode(MOTOR_DIR_PIN, OUTPUT);
    GPIO_otype(MOTOR_DIR_PIN, PUSH_PULL);

    // Initialize PWM: TIM3 Channel 1, 20 kHz
    PWM_init_us(MOTOR_PWM_PIN, MOTOR_PWM_PERIOD);

    // Configure PWM output
    GPIO_otype(MOTOR_PWM_PIN, PUSH_PULL);
    GPIO_ospeed(MOTOR_PWM_PIN, HIGH_SPEED);

    // Set initial duty ratio to zero
    PWM_duty(MOTOR_PWM_PIN, 0.0f);

    // Apply the initial compare value
    TIM3->EGR |= TIM_EGR_UG;
    TIM3->SR = ~TIM_SR_UIF;

    // Enable motor driver and wait for wake-up
    GPIO_write(MOTOR_SLEEP_PIN, HIGH);
    delay_ms(2);

    // Initialize motor variables
    motorRunning = false;
    motorStartTime = 0;
    motorDuration = 0;
}


// Start Motor
void Motor_start(float duty, uint32_t duration)
{
    // Reject invalid duty ratio or duration
    if (!(duty > 0.0f) || duration == 0)
    {
        Motor_stop();
        return;
    }

    // Limit maximum duty ratio
    if (duty > 1.0f)
        duty = 1.0f;

    // Set forward direction
    GPIO_write(MOTOR_DIR_PIN, LOW);

    // Set PWM duty ratio
    PWM_duty(MOTOR_PWM_PIN, duty);

    // Save vibration timing
    motorStartTime = msTicks;
    motorDuration = duration;

    // Update motor state
    motorRunning = true;
}


// Stop Motor
void Motor_stop(void)
{
    // Disable motor drive
    PWM_duty(MOTOR_PWM_PIN, 0.0f);
    GPIO_write(MOTOR_DIR_PIN, LOW);

    // Reset motor state
    motorRunning = false;
    motorDuration = 0;
}


// Motor Update
void Motor_update(void)
{
    // Skip if the motor is not running
    if (!motorRunning)
        return;

    // Check elapsed vibration time
    if ((msTicks - motorStartTime) >= motorDuration)
    {
        Motor_stop();
    }
}


// Check Motor State
bool Motor_isRunning(void)
{
    return motorRunning;
}