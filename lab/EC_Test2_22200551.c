/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee]
Student ID       : [Yejun Lee]
Created          : 11-23-2026 [WRITE THE DATE!!!!]
Language/ver     : C in VS Code

Description      : EC Test 2 (2026) Programming Test

                   Rename this file to  EC_Test2_yourID.c
/----------------------------------------------------------------*/


#include "stm32f411xe.h"
#include "ecSTM32F4v2.h"

//==================================================================
//  EC Library Include
//==================================================================
// HINT: use  ecSTM32F4v2.h
// HINT: make sure you included all library, including ADC etc
// YOUR CODE GOES HERE


//==================================================================
// User GPIO Pin definitions
//==================================================================
// SW1, SW2
#define SW1			PD_2
#define SW2			PA_4

// IR analog sensor, Ultrasonic TRIG / ECHO
#define IR_SEN		PA_1
#define TRIG		PB_9
#define ECHO		PA_6

#define ECHO_TICK_US 			10U
#define IR_THRESHOLD 			2000U
#define DISTANCE_THRESHOLD 		3U
#define COUNTDOWN_TIME 			3000U

// Siren : DC motor PWM, and the two direction pins
#define DC_SPEED	PA_9
#define DC_DIRA		PB_10
#define DC_DIRB		PC_12
#define MOTOR_DUTY  0.8f

// Status LEDs : LED_0, LED_1, LED_2
#define LED_0		PC_0
#define LED_1 		PC_1
#define LED_2		PC_2

// Countdown bar LEDs : LED_5, LED_6, LED_7
#define LED_5		PB_13
#define LED_6		PB_14
#define LED_7		PB_15


// FND segments
PinName_t pinFND[8]    = {PB_0, PB_1, PB_2, PB_3, PB_4, PB_5, PB_6, PB_7};

// FND digit select : FND_0 ~ FND_3
PinName_t selectFND[4] = {PA_10, PA_11, PC_4, PC_3};


//==================================================================
// Variables, functions
//==================================================================
// HINT: use   volatile uint32_t   instead of uint32_t if used in Interrupt ISR
// EXAMPLE: (you may change the variable's names)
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
    MODE_LOCK,
    MODE_COUNTDOWN,
    MODE_ALARM,
    MODE_UNLOCK
} SystemState;

SystemState state = MODE_LOCK;




//==================================================================
//  Setup
//==================================================================
void setup(void){
	RCC_PLL_init();					// System Clock = 84MHz
	SysTick_init();					// SysTick, 1 msec

	// USART2, 9600 baud
	USART2_init();
    USART2_baud(BAUD_9600);

	// SW1, SW2 : 
	GPIO_init(SW1, INPUT);
	GPIO_pupd(SW1, PU);
	GPIO_init(SW2, INPUT);
	GPIO_pupd(SW2, PU);

	// LEDs : status LEDs and the countdown bar
	GPIO_Output_Init(LED_0);	// LED_0(LOCK/COUNTDOWN)
	GPIO_Output_Init(LED_1);	// LED_1(ALARM)
	GPIO_Output_Init(LED_2);	// LED_2(UNLOCK)

	// LED_5,6,7
	GPIO_Output_Init(LED_5);
	GPIO_Output_Init(LED_6);
	GPIO_Output_Init(LED_7);

	// DC Motor (ARLAM) initalization
	GPIO_init(DC_DIRA, OUTPUT);
	GPIO_init(DC_DIRB, OUTPUT);



	FND_init(pinFND);
    FND_select_init(selectFND);   


	// Siren : DC motor. 
	PWM_init_us(DC_SPEED, 1000);
	PWM_duty(DC_SPEED, LOW);
	
	// Ultrasonic TRIG/ECHO
	//TRIG
	PWM_init(TRIG, 50);



	// Other Setup
	// YOUR CODE GOES HERE
	
}


//==================================================================
//  Main
//==================================================================
int main(void){
	setup();

	// YOUR CODE GOES HERE
	GPIO_write(LED_0, HIGH);
	GPIO_write(LED_1, LOW);
	GPIO_write(LED_2, LOW);
	GPIO_write(LED_5, LOW);
	GPIO_write(LED_6, LOW);
	GPIO_write(LED_7, LOW);
	
	while(1){
		// YOUR CODE GOES HERE
		// YOUR CODE GOES HERE
		// YOUR CODE GOES HERE
		
		MODE_Update();
		


		// Print to the serial monitor every 1 sec
		//     e.g.  printf("MODE=%lu IR=%lu DIST=%lu\r\n", ... );
		// HINT:  msTicks in ecSysTick2.h  is increasing at a 1 msec rate accurately.
		// You can use msTicks  to count every 1000 msec
		delay_ms(1);  // use this delay
	}
}




//==================================================================
//  Mode update, Output 
//==================================================================
void MODE_Update(void)
{
	switch (state)
	{
	case MODE_LOCK:
		// LED_0 ON / all other LEDs OFF
		GPIO_write(LED_0, HIGH);
		GPIO_write(LED_1, LOW);
		GPIO_write(LED_2, LOW);
		GPIO_write(LED_5, LOW);
		GPIO_write(LED_6, LOW);
		GPIO_write(LED_7, LOW);

		// DC motor Stopped
		PWM_duty(DC_SPEED, 0);
		break;

	case MODE_COUNTDOWN:
		GPIO_write(LED_0, HIGH);
		
		break;

	case MODE_ALARM:

		break;

	case MODE_UNLOCK:

		break;

	default:
	
		break;
	}


}



//==================================================================
//  Timer Interrupt Service Routine 
//==================================================================
// YOUR CODE GOES HERE
// YOUR CODE GOES HERE


//==================================================================
//  ADC Interrupt Service Routine : the injected conversion is done
//==================================================================
	// YOUR CODE GOES HERE
	// YOUR CODE GOES HERE



//==================================================================
//  Input Capture Interrupt Service Routine : the ECHO pulse
//==================================================================
// YOUR CODE GOES HERE
// YOUR CODE GOES HERE


//==================================================================
//  EXTI Interrupt Service Routines : SW1 and SW2
//==================================================================
//SW1
void EXTI2_IRQHandler(void) {
    if(is_pending_EXTI(SW1)) {
        state = MODE_LOCK;

        clear_pending_EXTI(SW1);
    }
}

//SW2
void EXTI4_IRQHandler(void) {
	if (is_pending_EXTI(SW2)) {   
		state = MODE_UNLOCK;
		
		clear_pending_EXTI(SW2);
	}
}

// GPIO Output Initialization
void GPIO_Output_Init(PinName_t pin)
{
	GPIO_init(pin, OUTPUT);
	GPIO_pupd(pin, PU);
	GPIO_otype(pin, OPEN_DRAIN);
	GPIO_ospeed(pin, MEDIUM_SPEED);

	GPIO_write(pin, LOW);
}