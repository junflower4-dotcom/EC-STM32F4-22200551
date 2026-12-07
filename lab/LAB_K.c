
/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee]
Student ID       : [22200551]
Created          : 11-23-2026
Language/ver     : C in VS Code

Description      : EC Test 2 (2026) Programming Test
                   Factory Security System Detector
/----------------------------------------------------------------*/

#include "stm32f411xe.h"
#include "ecSTM32F4v2.h"

//==================================================================
// User GPIO Pin definitions
//==================================================================

// SW1, SW2
#define SW1         PD_2
#define SW2         PA_4

// IR analog sensor, Ultrasonic TRIG / ECHO
#define IR_SEN      PA_1
#define TRIG        PB_9
#define ECHO        PA_6

#define ECHO_TICK_US       10U
#define IR_THRESHOLD       2000U
#define DIST_THRESHOLD     3U
#define COUNTDOWN_TIME     3000U

// Siren : DC motor
#define DC_SPEED    PA_9
#define DC_DIRA     PB_10
#define DC_DIRB     PC_12
#define MOTOR_DUTY  0.8f

// Status LEDs
#define LED_0       PC_0
#define LED_1       PC_1
#define LED_2       PC_2

// Countdown LEDs
#define LED_5       PB_13
#define LED_6       PB_14
#define LED_7       PB_15

// FND segments
PinName_t pinFND[8] = {
    PB_0, PB_1, PB_2, PB_3,
    PB_4, PB_5, PB_6, PB_7
};

// FND digit select
PinName_t selectFND[4] = {
    PA_10, PA_11, PC_4, PC_3
};


//==================================================================
// Variables and Functions
//==================================================================

// IR Sensor
volatile uint32_t ir_val = 0;
volatile uint32_t ir_valid = 0;

// Ultrasonic Sensor
volatile uint32_t counts = 0;
volatile uint32_t echo_start = 0;
volatile uint32_t echo_end = 0;
volatile uint32_t echo_us = 0;

volatile uint32_t echo_rise_valid = 0;
volatile uint32_t echo_valid = 0;
volatile uint32_t echo_last_ms = 0;

volatile uint32_t dist_cm = 0;

// Switch event flags
volatile uint32_t sw1_flag = 0;
volatile uint32_t sw2_flag = 0;

// Time variables
uint32_t countdown_start = 0;
uint32_t serial_start = 0;

// FND
uint32_t fnd_digit = 0;
uint32_t fnd_value = 0;

// FSM
typedef enum {
    MODE_LOCK = 0,
    MODE_COUNTDOWN,
    MODE_ALARM,
    MODE_UNLOCK
} SystemState;

SystemState state = MODE_LOCK;

// Function prototypes
void setup(void);
void MODE_Update(void);
void MODE_Output(uint32_t elapsed);
void GPIO_Output_Init(PinName_t pin);
void FND_Update(void);


//==================================================================
// Setup
//==================================================================

void setup(void)
{
    // System Clock = 84MHz
    // SysTick = 1ms
    MCU_init();

    // USART2 : 9600 baud
    USART2_init();
    USART2_baud(BAUD_9600);

    //--------------------------------------------------------------
    // SW1, SW2
    //--------------------------------------------------------------

    GPIO_init(SW1, INPUT);
    GPIO_pupd(SW1, PU);

    GPIO_init(SW2, INPUT);
    GPIO_pupd(SW2, PU);

    //--------------------------------------------------------------
    // Status LEDs
    //--------------------------------------------------------------

    GPIO_Output_Init(LED_0);
    GPIO_Output_Init(LED_1);
    GPIO_Output_Init(LED_2);

    // Countdown LEDs
    GPIO_Output_Init(LED_5);
    GPIO_Output_Init(LED_6);
    GPIO_Output_Init(LED_7);

    //--------------------------------------------------------------
    // DC Motor
    //--------------------------------------------------------------

    GPIO_Output_Init(DC_DIRA);
    GPIO_Output_Init(DC_DIRB);

    GPIO_write(DC_DIRA, LOW);
    GPIO_write(DC_DIRB, LOW);

    // TIM1_CH2 : PWM period = 1ms
    PWM_init_us(DC_SPEED, 1000);
    PWM_duty(DC_SPEED, 0.0f);

    // Apply zero duty immediately
    TIM1->EGR = TIM_EGR_UG;

    //--------------------------------------------------------------
    // Initial State : LOCK
    //--------------------------------------------------------------

    state = MODE_LOCK;
    MODE_Output(0);

    //--------------------------------------------------------------
    // FND
    //--------------------------------------------------------------

    FND_init(pinFND);
    FND_select_init(selectFND);

    // Disable all digits initially
    for (int i = 0; i < 4; i++) {
        GPIO_write(selectFND[i], LOW);
    }

    // TIM5 : FND multiplexing every 1ms
    TIM_UI_init(TIM5, 1);

    TIM5->EGR = TIM_EGR_UG;
    clear_UIF(TIM5);

    NVIC_SetPriority(TIM5_IRQn, 3);

    //--------------------------------------------------------------
    // IR Sensor : Injected ADC
    //--------------------------------------------------------------

    JADC_init(IR_SEN);

    // TIM2 TRGO : every 10ms
    JADC_trigger_init(TIM2, 10, ADC_RISE);

    TIM2->EGR = TIM_EGR_UG;

    //--------------------------------------------------------------
    // Ultrasonic Sensor : ECHO
    //--------------------------------------------------------------

    // TIM3_CH1 : Rising edge
    ICAP_init(ECHO, IC_RISE);

    // TIM3_CH2 : Falling edge
    ICAP_ICn_init(ECHO, IC_FALL, IC_2);

    // Counter tick = 10us
    ICAP_tick(ECHO, ECHO_TICK_US);

    // Overflow handled using 16-bit modular subtraction
    TIM_UI_disable(TIM3);

    TIM3->SR = 0;

    NVIC_SetPriority(TIM3_IRQn, 1);

    //--------------------------------------------------------------
    // Ultrasonic Sensor : TRIG
    //--------------------------------------------------------------

    // TIM4_CH4 : PWM period = 50ms
    PWM_init(TRIG, 50);

    // Trigger pulse = 10us
    PWM_pulsewidth_us(TRIG, 10);

    // Ensure exact 10 ticks at 1MHz counter clock
    TIM4->CCR4 = 10U;
    TIM4->EGR = TIM_EGR_UG;

    //--------------------------------------------------------------
    // External Interrupts
    //--------------------------------------------------------------

    EXTI_init(SW1, FALL, 0);
    EXTI_init(SW2, FALL, 0);

    // Clear pending flags
    EXTI->PR = (1U << 2) | (1U << 4);
}


//==================================================================
// Main
//==================================================================

int main(void)
{
    setup();

    serial_start = msTicks;

    while (1)
    {
        //----------------------------------------------------------
        // FSM Update and Output
        //----------------------------------------------------------

        MODE_Update();

        //----------------------------------------------------------
        // Serial Monitor : Every 1 second
        //----------------------------------------------------------

        if ((uint32_t)(msTicks - serial_start) >= 1000U)
        {
            serial_start += 1000U;

            printf("MODE=%lu IR=%lu DIST=%lu\r\n",
                   (unsigned long)state,
                   (unsigned long)ir_val,
                   (unsigned long)dist_cm);
        }

        delay_ms(1);
    }
}


//==================================================================
// GPIO Output Initialization
//==================================================================

void GPIO_Output_Init(PinName_t pin)
{
    GPIO_init(pin, OUTPUT);
    GPIO_pupd(pin, NO_PUPD);
    GPIO_otype(pin, PUSH_PULL);
    GPIO_ospeed(pin, MEDIUM_SPEED);

    GPIO_write(pin, LOW);
}


//==================================================================
// Mode Update : Next State Logic
//==================================================================

void MODE_Update(void)
{
    uint32_t now = msTicks;
    uint32_t elapsed = 0;

    uint32_t sw1_event;
    uint32_t sw2_event;

    uint32_t ir_detect;
    uint32_t door_detect;

    uint32_t echo_snapshot;
    uint32_t echo_time;
    uint32_t echo_ready;

    //--------------------------------------------------------------
    // Read and clear interrupt event flags
    //--------------------------------------------------------------

    __disable_irq();

    sw1_event = sw1_flag;
    sw2_event = sw2_flag;

    sw1_flag = 0;
    sw2_flag = 0;

    echo_snapshot = echo_us;
    echo_time = echo_last_ms;
    echo_ready = echo_valid;

    __enable_irq();

    //--------------------------------------------------------------
    // Intruder Detection
    //--------------------------------------------------------------

    // Window detection : IR Sensor
    ir_detect = ir_valid &&
                (ir_val > IR_THRESHOLD);

    // Door detection : Ultrasonic Sensor
    // Use pulse width before integer distance truncation
    door_detect = echo_ready &&
                  ((uint32_t)(msTicks - echo_time) < 200U) &&
                  ((echo_snapshot * 343U) <
                   (DIST_THRESHOLD * 20000U));

    //--------------------------------------------------------------
    // SW1 / SW2 : Global State Transition
    //--------------------------------------------------------------

    // SW1 : UNLOCK from any mode
    if (sw1_event)
    {
        state = MODE_UNLOCK;
        MODE_Output(0);
        return;
    }

    // SW2 : LOCK from any mode
    if (sw2_event)
    {
        state = MODE_LOCK;
        countdown_start = 0;

        MODE_Output(0);
        return;
    }

    //--------------------------------------------------------------
    // FSM
    //--------------------------------------------------------------

    switch (state)
    {
        case MODE_LOCK:

            // Detect either window or door intrusion
            if (ir_detect || door_detect)
            {
                countdown_start = now;
                state = MODE_COUNTDOWN;
            }

            break;


        case MODE_COUNTDOWN:

            // Elapsed time after intrusion detection
            elapsed = now - countdown_start;

            // 3-second grace period expired
            if (elapsed >= COUNTDOWN_TIME)
            {
                state = MODE_ALARM;
            }

            break;


        case MODE_ALARM:

            // Keep alarm active until SW1 or SW2
            break;


        case MODE_UNLOCK:

            // Ignore intrusion while unlocked
            // Return to LOCK only when SW2 is pressed
            break;


        default:

            state = MODE_LOCK;
            break;
    }

    //--------------------------------------------------------------
    // Update Outputs
    //--------------------------------------------------------------

    MODE_Output(elapsed);
}


//==================================================================
// Mode Output : LED and Motor
//==================================================================

void MODE_Output(uint32_t elapsed)
{
    switch (state)
    {
        //----------------------------------------------------------
        // MODE 0 : LOCK
        //----------------------------------------------------------

        case MODE_LOCK:

            GPIO_write(LED_0, HIGH);
            GPIO_write(LED_1, LOW);
            GPIO_write(LED_2, LOW);

            GPIO_write(LED_7, LOW);
            GPIO_write(LED_6, LOW);
            GPIO_write(LED_5, LOW);

            PWM_duty(DC_SPEED, 0.0f);

            GPIO_write(DC_DIRA, LOW);
            GPIO_write(DC_DIRB, LOW);

            break;


        //----------------------------------------------------------
        // MODE 1 : COUNTDOWN
        //----------------------------------------------------------

        case MODE_COUNTDOWN:

            GPIO_write(LED_0, HIGH);
            GPIO_write(LED_1, LOW);
            GPIO_write(LED_2, LOW);

            PWM_duty(DC_SPEED, 0.0f);

            GPIO_write(DC_DIRA, LOW);
            GPIO_write(DC_DIRB, LOW);

            // 0 ~ 1 second : 111
            // 1 ~ 2 second : 110
            // 2 ~ 3 second : 100

            GPIO_write(LED_7, elapsed < 3000U);
            GPIO_write(LED_6, elapsed < 2000U);
            GPIO_write(LED_5, elapsed < 1000U);

            break;


        //----------------------------------------------------------
        // MODE 2 : ALARM
        //----------------------------------------------------------

        case MODE_ALARM:

            GPIO_write(LED_0, LOW);
            GPIO_write(LED_1, HIGH);
            GPIO_write(LED_2, LOW);

            GPIO_write(LED_7, LOW);
            GPIO_write(LED_6, LOW);
            GPIO_write(LED_5, LOW);

            // Run DC motor
            GPIO_write(DC_DIRA, HIGH);
            GPIO_write(DC_DIRB, LOW);

            PWM_duty(DC_SPEED, MOTOR_DUTY);

            break;


        //----------------------------------------------------------
        // MODE 3 : UNLOCK
        //----------------------------------------------------------

        case MODE_UNLOCK:

            GPIO_write(LED_0, LOW);
            GPIO_write(LED_1, LOW);
            GPIO_write(LED_2, HIGH);

            GPIO_write(LED_7, LOW);
            GPIO_write(LED_6, LOW);
            GPIO_write(LED_5, LOW);

            // Stop DC motor
            PWM_duty(DC_SPEED, 0.0f);

            GPIO_write(DC_DIRA, LOW);
            GPIO_write(DC_DIRB, LOW);

            break;


        default:
            break;
    }
}


//==================================================================
// FND Update
//==================================================================

void FND_Update(void)
{
    // Disable all digits to prevent ghosting
    for (int i = 0; i < 4; i++)
    {
        GPIO_write(selectFND[i], LOW);
    }

    if (fnd_digit == 0)
    {
        // Read one distance value for both digits
        fnd_value = dist_cm;

        // Maximum display value : 99 cm
        if (fnd_value > 99U)
        {
            fnd_value = 99U;
        }

        // FND_0 : Ones
        FND_display(fnd_value % 10U);
        FND_select(0);

        fnd_digit = 1;
    }
    else
    {
        // FND_1 : Tens
        FND_display(fnd_value / 10U);
        FND_select(1);

        fnd_digit = 0;
    }
}


//==================================================================
// Timer Interrupt Service Routine : FND
//==================================================================

void TIM5_IRQHandler(void)
{
    if (is_UIF(TIM5))
    {
        FND_Update();

        clear_UIF(TIM5);
    }
}


//==================================================================
// ADC Interrupt Service Routine : IR Sensor
//==================================================================

void ADC_IRQHandler(void)
{
    // Injected conversion complete
    if (is_ADC_JEOC())
    {
        ir_val = JADC_read(1);
        ir_valid = 1;

        clear_ADC_JEOC();
    }
}


//==================================================================
// Input Capture Interrupt Service Routine : ECHO
//==================================================================

void TIM3_IRQHandler(void)
{
    // Discard measurements if capture overrun occurs
    if (TIM3->SR & (TIM_SR_CC1OF | TIM_SR_CC2OF))
    {
        (void)ICAP_read(ECHO, IC_1);
        (void)ICAP_read(ECHO, IC_2);

        TIM3->SR = ~(TIM_SR_CC1OF | TIM_SR_CC2OF |
                     TIM_SR_CC1IF | TIM_SR_CC2IF);

        echo_rise_valid = 0;
        return;
    }

    //--------------------------------------------------------------
    // IC1 : Rising Edge
    //--------------------------------------------------------------

    if (is_CCIF(TIM3, IC_1))
    {
        echo_start = ICAP_read(ECHO, IC_1);

        echo_rise_valid = 1;

        clear_CCIF(TIM3, IC_1);
    }

    //--------------------------------------------------------------
    // IC2 : Falling Edge
    //--------------------------------------------------------------

    if (is_CCIF(TIM3, IC_2))
    {
        echo_end = ICAP_read(ECHO, IC_2);

        clear_CCIF(TIM3, IC_2);

        if (echo_rise_valid)
        {
            // Handle one 16-bit timer wraparound
            counts = (uint16_t)(echo_end - echo_start);

            // Counter tick = 10us
            uint32_t pulse = counts * ECHO_TICK_US;

            // Reject zero or excessively long pulse widths
            if (pulse > 0U && pulse <= 40000U)
            {
                echo_us = pulse;

                // Distance in cm
                // Sound velocity = 343m/s
                dist_cm = (echo_us * 343U) / 20000U;

                echo_last_ms = msTicks;
                echo_valid = 1;
            }

            echo_rise_valid = 0;
        }
    }
}


//==================================================================
// EXTI Interrupt Service Routines : SW1 and SW2
//==================================================================

// SW1 : UNLOCK
void EXTI2_IRQHandler(void)
{
    static uint32_t last_sw1 = 0;
    static uint32_t first_sw1 = 1;

    if (is_pending_EXTI(SW1))
    {
        uint32_t now = msTicks;

        // 50ms software debounce
        if (first_sw1 ||
            (uint32_t)(now - last_sw1) >= 50U)
        {
            sw1_flag = 1;

            last_sw1 = now;
            first_sw1 = 0;
        }

        // EXTI pending register : Write 1 to clear
        EXTI->PR = (1U << 2);
    }
}


// SW2 : LOCK
void EXTI4_IRQHandler(void)
{
    static uint32_t last_sw2 = 0;
    static uint32_t first_sw2 = 1;

    if (is_pending_EXTI(SW2))
    {
        uint32_t now = msTicks;

        // 50ms software debounce
        if (first_sw2 ||
            (uint32_t)(now - last_sw2) >= 50U)
        {
            sw2_flag = 1;

            last_sw2 = now;
            first_sw2 = 0;
        }

        EXTI->PR = (1U << 4);
    }
}
