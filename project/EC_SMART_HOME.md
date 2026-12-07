
## Description with Code

### 1. Global Variables and Definitions

> Defines the GPIO pins, PWM parameters, sensor thresholds, timing constants, system states, and global variables used for the Smart Home Management System.

**Code**

```c
#include "ecSTM32F4v2.h"

// Ventilation Fan PWM
#define VENTILATION_PWM_PIN         PB_7
#define VENTILATION_PWM_PERIOD_US   1000

// Servo Motor PWM
#define SERVO_PWM_PIN               PC_7
#define SERVO_PWM_PERIOD            20

// RGB LED
#define RGB_RED                     PB_13
#define RGB_GREEN                   PB_14
#define RGB_BLUE                    PB_15

// Analog Sensors
#define LIGHT_SENSOR                PA_0
#define POTENTIO                    PC_1

// Digital Sensors
#define DHT11_PIN                   PA_6
#define PIR_PIN                     PB_3

// User Input
#define PIN_BUTTON                  PA_10

// Ventilation Thresholds
#define HUMIDITY_UPPER_THRESHOLDS       70
#define TEMPERATURE_UPPER_THRESHOLDS    28
#define HUMIDITY_LOWER_THRESHOLDS       60
#define TEMPERATURE_LOWER_THRESHOLDS    26

// Timer Settings: TIM1 = 250 ms
#define AWAY_DELAY_TICKS        20
#define ENTRANCE_LIGHT_TICKS    12
#define AWAY_YELLOW_TICKS       12
#define ALARM_BLINK_TICKS       2
#define VENT_BLINK_TICKS        4

// Sensor Update Period
#define DHT11_PERIOD_MS         2000

// Servo Configuration
#define SERVO_MIN               0
#define SERVO_MAX               180
#define PULSE_MIN_US            500
#define PULSE_MAX_US            2500
#define SERVO_START             40

// Motor Control
#define FAN_ON_DUTY             0.8f
#define SERVO_OPEN_ANGLE        90
#define SERVO_CLOSE_ANGLE       40

// FSM States
typedef enum {
    MODE_HOME,
    MODE_AWAY_EXIT,
    MODE_AWAY,
    MODE_ALARM
} SystemState;

SystemState state = MODE_HOME;

// Interrupt Event Flags
volatile uint8_t buttonEvent   = 0;
volatile uint8_t pirEvent      = 0;
volatile uint32_t controlTicks = 0;

// DHT11 Variables
int temperatuer = 0;
int humidity = 0;
uint8_t dhtValid = 0;
uint32_t dhtErrorCount = 0;
uint32_t lastDhtMs = 0;

// ADC Variables
volatile uint16_t lightADC = 0;
volatile uint16_t potentioADC = 0;
volatile uint8_t adcUpdated = 0;

uint8_t roomDark = 0;

// Ventilation Variables
uint8_t ventOn = 0;
uint8_t lastVentOn = 0;

// Entrance Lighting Variables
uint8_t entranceLightOn = 0;
uint32_t entranceStartTick = 0;

// FSM Timing Variables
uint32_t alarmStartTick = 0;
uint32_t awayStartTick = 0;

// Bluetooth Variables
volatile uint8_t bluetoothRxFlag = 0;
volatile char bluetoothRxData = 0;

uint8_t stateChanged = 0;
uint8_t ventChanged = 0;
```

**Description**

**Pin Definitions**

- `VENTILATION_PWM_PIN`: Defines PB7 (TIM4_CH2) as the PWM output for controlling the ventilation fan.
- `SERVO_PWM_PIN`: Defines PC7 (TIM3_CH2) as the PWM output for controlling the window servo motor.
- `RGB_RED`, `RGB_GREEN`, `RGB_BLUE`: Define PB13, PB14, and PB15 as the RGB LED outputs.
- `LIGHT_SENSOR`: Defines PA0 as the analog input for measuring ambient light intensity.
- `POTENTIO`: Defines PC1 as the analog input used to adjust the lighting threshold.
- `DHT11_PIN`: Defines PA6 as the digital input/output pin for the DHT11 temperature and humidity sensor.
- `PIR_PIN`: Defines PB3 as the digital input for detecting motion.
- `PIN_BUTTON`: Defines PA10 as the external interrupt input for switching HOME and AWAY modes.

**PWM Configuration**

- `VENTILATION_PWM_PERIOD_US`: Sets the fan PWM period to 1000 μs, corresponding to a frequency of 1 kHz.
- `SERVO_PWM_PERIOD`: Sets the servo PWM period to 20 ms, corresponding to a frequency of 50 Hz.
- `FAN_ON_DUTY`: Sets the fan PWM duty ratio to 80% when ventilation is activated.
- `SERVO_OPEN_ANGLE`: Sets the window-opening servo angle to 90°.
- `SERVO_CLOSE_ANGLE`: Sets the window-closing servo angle to 40°.
- `SERVO_START`: Initializes the servo at 40°.

**Ventilation Thresholds**

- `TEMPERATURE_UPPER_THRESHOLDS`: Starts ventilation when the temperature exceeds 28°C.
- `HUMIDITY_UPPER_THRESHOLDS`: Starts ventilation when the humidity exceeds 70%.
- `TEMPERATURE_LOWER_THRESHOLDS`: Defines the temperature threshold of 26°C for stopping ventilation.
- `HUMIDITY_LOWER_THRESHOLDS`: Defines the humidity threshold of 60% for stopping ventilation.

The ventilation system uses different ON and OFF thresholds to implement hysteresis and reduce repeated switching near the threshold values.

**Timer Configuration**

- `AWAY_DELAY_TICKS`: Defines a 5-second exit delay using 20 timer ticks.
- `ENTRANCE_LIGHT_TICKS`: Defines a 3-second entrance lighting duration.
- `AWAY_YELLOW_TICKS`: Defines a 3-second Yellow LED indication after entering AWAY_EXIT.
- `ALARM_BLINK_TICKS`: Defines a 0.5-second interval for Red LED blinking.
- `VENT_BLINK_TICKS`: Defines a 1-second interval for Green LED blinking.
- `DHT11_PERIOD_MS`: Sets the temperature and humidity measurement interval to 2000 ms.

**System States**

- `MODE_HOME`: Normal home operation with automatic lighting and ventilation.
- `MODE_AWAY_EXIT`: A 5-second preparation period before entering AWAY mode.
- `MODE_AWAY`: Security monitoring mode in which motion detection can trigger an alarm.
- `MODE_ALARM`: Intrusion alarm mode activated by PIR motion detection.

**Global Variables**

- `state`: Stores the current FSM state.
- `buttonEvent`: Indicates that a valid button interrupt has occurred.
- `pirEvent`: Indicates that the PIR sensor has detected motion.
- `controlTicks`: Stores the number of TIM1 update interrupts.
- `temperatuer`, `humidity`: Store the most recently measured temperature and humidity values.
- `dhtValid`: Indicates whether a valid DHT11 measurement has been obtained.
- `lightADC`, `potentioADC`: Store the ADC conversion results.
- `adcUpdated`: Indicates that new ADC data is available.
- `roomDark`: Stores the result of comparing the light sensor and potentiometer values.
- `ventOn`: Stores the current ventilation state.
- `entranceLightOn`: Indicates whether entrance lighting is active.
- `bluetoothRxData`: Stores the received Bluetooth character.
- `stateChanged`, `ventChanged`: Indicate changes that must be reported through Bluetooth.

The `volatile` keyword is used for variables shared between interrupt handlers and the main program.

---

### 2. setup()

> Initializes the MCU clock, GPIO, EXTI, PWM, DHT11, injected ADC, TIM1, LCD, and USART communication interfaces.

**Code**

```c
void setup(void)
{
    // 1. MCU Clock Initialization
    RCC_PLL_init();
    SysTick_init();

    // 2. RGB LED Initialization
    GPIO_init(RGB_RED, OUTPUT);
    GPIO_init(RGB_GREEN, OUTPUT);
    GPIO_init(RGB_BLUE, OUTPUT);

    GPIO_write(RGB_RED, LOW);
    GPIO_write(RGB_GREEN, LOW);
    GPIO_write(RGB_BLUE, LOW);

    // 3. Button Initialization
    GPIO_init(PIN_BUTTON, INPUT);
    GPIO_pupd(PIN_BUTTON, PD);

    // 4. PIR Sensor Initialization
    GPIO_init(PIR_PIN, INPUT);

    // 5. External Interrupt Initialization
    EXTI_init(PIN_BUTTON, RISE, 9);
    EXTI_init(PIR_PIN, RISE, 10);

    // 6. Ventilation Fan PWM Initialization
    PWM_init_us(
        VENTILATION_PWM_PIN,
        VENTILATION_PWM_PERIOD_US
    );

    PWM_duty(VENTILATION_PWM_PIN, 0.0f);

    // 7. Servo PWM Initialization
    PWM_init(SERVO_PWM_PIN, SERVO_PWM_PERIOD);
    Servo_setAngle(SERVO_START);

    // 8. DHT11 Initialization
    DHT11_init(DHT11_PIN);

    // 9. Injected ADC Initialization
    PinName_t seqCHn[2] = {
        LIGHT_SENSOR,
        POTENTIO
    };

    JADC_init(LIGHT_SENSOR);
    JADC_init(POTENTIO);

    JADC_sequence(seqCHn, 2);
    JADC_trigger_init(TIM5, 125, ADC_RISE);

    // 10. Control Timer Initialization
    TIM_UI_init(TIM1, 250);

    // 11. LCD Initialization
    I2C1_init();
    LCD_init();

    // 12. Serial Communication Initialization
    USART2_init();

    USART_init(
        USART6,
        PA_11,
        PA_12,
        BAUD_9600
    );
}
```

**Description**

1. `RCC_PLL_init()` configures the system clock using the PLL.
2. `SysTick_init()` initializes SysTick for millisecond-based timing.
3. `GPIO_init()` configures PB13–PB15 as digital outputs for the RGB LED.
4. `GPIO_write()` initializes all RGB LED outputs to LOW.
5. `GPIO_pupd(PIN_BUTTON, PD)` configures PA10 with an internal pull-down resistor.
6. `EXTI_init(PIN_BUTTON, RISE, 9)` enables the button interrupt on the rising edge.
7. `EXTI_init(PIR_PIN, RISE, 10)` enables PIR motion detection using an external interrupt.
8. `PWM_init_us()` configures TIM4 Channel 2 with a 1 kHz PWM signal for the ventilation fan.
9. `PWM_init()` configures TIM3 Channel 2 with a 20 ms PWM period for the servo motor.
10. `Servo_setAngle(SERVO_START)` initializes the servo at 40°.
11. `DHT11_init()` initializes the temperature and humidity sensor.
12. `JADC_sequence()` configures the light sensor and potentiometer as two injected ADC conversion channels.
13. `JADC_trigger_init()` configures TIM5 to trigger ADC conversion at a 125 ms interval.
14. `TIM_UI_init()` initializes TIM1 to generate a periodic update interrupt every 250 ms.
15. `I2C1_init()` and `LCD_init()` initialize the LCD communication interface.
16. `USART2_init()` initializes the USART2 communication interface.
17. `USART_init(USART6, ...)` initializes USART6 at 9600 baud for Bluetooth communication.

**Timer Calculation**

The control timer operates with a period of 250 ms.

$$
T_{control} = 250\ ms = 0.25\ s
$$

The number of timer ticks for a desired duration is calculated as:

$$
N_{ticks} = \frac{T_{desired}}{T_{control}}
$$

For the 5-second AWAY delay:

$$
N_{AWAY} = \frac{5}{0.25} = 20
$$

For the 3-second entrance lighting duration:

$$
N_{Entrance} = \frac{3}{0.25} = 12
$$

**Parameter**

- None.

**Return**

- `void`: No return value.

---

### 3. main()

> Continuously updates sensor measurements, processes input events, executes the FSM, controls output devices, and sends status notifications through Bluetooth.

**Code**

```c
int main(void)
{
    setup();

    lastDhtMs = msTicks;

    while(1) {

        // Read and Update Sensor Values
        DHT11_Update();
        JADC_Update();

        // Process Input Events
        Event_Process();
        Bluetooth_Process();

        // Execute Finite State Machine
        FSM_Update();

        // System Output
        Motor_Control();
        LED_Control();
        LCD_Control();

        // Bluetooth Notifications
        Bluetooth_Notify();
    }
}
```

**Description**

1. Calls `setup()` to initialize all MCU peripherals and hardware devices.
2. Initializes `lastDhtMs` with the current SysTick time.
3. Calls `DHT11_Update()` to periodically measure temperature and humidity.
4. Calls `JADC_Update()` to process the latest light sensor and potentiometer measurements.
5. Calls `Event_Process()` to handle button events generated by EXTI.
6. Calls `Bluetooth_Process()` to interpret commands received through USART6.
7. Calls `FSM_Update()` to execute the task corresponding to the current system state.
8. Calls `Motor_Control()` to control the ventilation fan and window servo.
9. Calls `LED_Control()` to determine the RGB LED output according to the system state and priority.
10. Calls `LCD_Control()` to update the LCD when the displayed information changes.
11. Calls `Bluetooth_Notify()` to transmit system status changes to the connected Bluetooth terminal.

The program uses an infinite main loop to perform continuous system monitoring and control.

Interrupt handlers are responsible for capturing input events and updating shared variables, while the main loop performs the primary system control operations.

**Parameter**

- None.

**Return**

- `int`: The program normally remains in the infinite loop.

---

### 4. FSM_Update() and Change_State()

> Implements the Finite State Machine (FSM) to manage HOME, AWAY_EXIT, AWAY, and ALARM modes.

**Code**

```c
void FSM_Update(void)
{
    switch (state)
    {
        case MODE_HOME:
            HOME_Task();
            break;

        case MODE_AWAY_EXIT:
            AWAY_Exit_Task();
            break;

        case MODE_AWAY:
            AWAY_Task();
            break;

        case MODE_ALARM:
            ALARM_Task();
            break;

        default:
            Change_State(MODE_HOME);
            break;
    }
}
```

```c
void Change_State(SystemState next_state)
{
    // Prevent Redundant State Transitions
    if (state == next_state) {
        return;
    }

    state = next_state;
    stateChanged = 1;

    // Disable Ventilation Outside HOME
    if (next_state != MODE_HOME) {

        if (ventOn) {
            ventOn = 0;
            ventChanged = 1;
        }

        entranceLightOn = 0;
    }

    // Initialize Variables for New State
    switch (next_state)
    {
        case MODE_HOME:
            pirEvent = 0;
            entranceLightOn = 0;
            break;

        case MODE_AWAY_EXIT:
            awayStartTick = controlTicks;
            pirEvent = 0;
            break;

        case MODE_AWAY:
            pirEvent = 0;
            break;

        case MODE_ALARM:
            alarmStartTick = controlTicks;
            pirEvent = 0;
            break;

        default:
            break;
    }
}
```

**Description**

**FSM_Update()**

- Uses a `switch` statement to execute the appropriate task according to the current state.
- `MODE_HOME` executes automatic lighting and ventilation functions.
- `MODE_AWAY_EXIT` manages the exit countdown.
- `MODE_AWAY` monitors PIR motion events.
- `MODE_ALARM` maintains the intrusion alarm state.

**Change_State()**

1. Compares the current state with `next_state` and returns if no transition is required.
2. Updates the global `state` variable.
3. Sets `stateChanged = 1` to request a Bluetooth status notification.
4. Disables ventilation when leaving HOME mode.
5. Clears entrance lighting when entering a non-HOME mode.
6. Records `awayStartTick` when entering AWAY_EXIT.
7. Records `alarmStartTick` when entering ALARM.
8. Clears previous PIR events to prevent old motion events from affecting the new state.

The system separates state transitions from output control to improve modularity and maintainability.

**Parameter**

- `next_state`: Target FSM state. Used only by `Change_State()`.

**Return**

- `void`: No return value.

---

### 5. HOME_Task(), AWAY_Exit_Task(), AWAY_Task(), and ALARM_Task()

> Defines the control behavior for each FSM state.

**Code**

```c
void HOME_Task(void)
{
    // PIR Motion Detection
    if (pirEvent) {
        pirEvent = 0;

        entranceLightOn = 1;
        entranceStartTick = controlTicks;
    }

    // Entrance Lighting Duration
    if (entranceLightOn) {

        uint32_t elapsed =
            (uint32_t)(controlTicks - entranceStartTick);

        if (elapsed >= ENTRANCE_LIGHT_TICKS) {
            entranceLightOn = 0;
        }
    }

    Ventilation_Control();
}
```

```c
void AWAY_Exit_Task(void)
{
    // Ignore PIR Events During Exit Delay
    pirEvent = 0;

    uint32_t elapsed =
        (uint32_t)(controlTicks - awayStartTick);

    if (elapsed >= AWAY_DELAY_TICKS) {
        Change_State(MODE_AWAY);
    }
}
```

```c
void AWAY_Task(void)
{
    if (pirEvent) {
        pirEvent = 0;

        Change_State(MODE_ALARM);
    }
}
```

```c
void ALARM_Task(void)
{
    pirEvent = 0;
}
```

**Description**

**HOME_Task()**

1. Checks `pirEvent` to determine whether motion has been detected.
2. Activates `entranceLightOn` when a PIR event occurs.
3. Records the detection time in `entranceStartTick`.
4. Calculates the elapsed time using `controlTicks`.
5. Turns off entrance lighting after 12 ticks, corresponding to 3 seconds.
6. Calls `Ventilation_Control()` to manage the indoor environment.

**AWAY_Exit_Task()**

1. Ignores PIR motion events during the exit preparation period.
2. Calculates the time elapsed since entering AWAY_EXIT.
3. Transitions to MODE_AWAY when 20 ticks, or 5 seconds, have elapsed.

**AWAY_Task()**

1. Monitors the PIR event flag.
2. Changes the system state to MODE_ALARM when motion is detected.
3. Clears the processed PIR event.

**ALARM_Task()**

- Clears additional PIR events while the alarm is active.
- The alarm remains active until a valid Bluetooth command changes the state.

**Parameter**

- None.

**Return**

- `void`: No return value.

---

### 6. DHT11_Update()

> Reads the temperature and humidity sensor at a 2-second interval and stores the latest valid measurements.

**Code**

```c
void DHT11_Update(void)
{
    // Check Measurement Interval
    if ((uint32_t)(msTicks - lastDhtMs)
        < DHT11_PERIOD_MS) {
        return;
    }

    // Read DHT11 Sensor
    int err = DHT11_read();

    lastDhtMs = msTicks;

    if (err == DHT11_OK) {

        temperatuer = DHT11_temperature();
        humidity = DHT11_humidity();

        dhtValid = 1;
    }
    else {
        dhtErrorCount++;
    }
}
```

**Description**

1. Uses `msTicks` to check whether the 2000 ms measurement interval has elapsed.
2. Calls `DHT11_read()` to acquire temperature and humidity measurements.
3. Updates `lastDhtMs` after attempting the measurement.
4. Stores the measured temperature and humidity when the sensor returns `DHT11_OK`.
5. Sets `dhtValid = 1` after a successful measurement.
6. Increments `dhtErrorCount` when a sensor reading fails.

The system uses the latest valid measurements to determine whether automatic ventilation should be activated or deactivated.

**Parameter**

- None.

**Return**

- `void`: No return value.

---

### 7. JADC_Update()

> Processes the injected ADC conversion results from the light sensor and potentiometer to determine whether the room is dark.

**Code**

```c
void JADC_Update(void)
{
    if (!adcUpdated) {
        return;
    }

    uint16_t lightValue;
    uint16_t thresholdValue;

    // Critical Section
    uint32_t primask = __get_PRIMASK();

    __disable_irq();

    lightValue = lightADC;
    thresholdValue = potentioADC;
    adcUpdated = 0;

    __set_PRIMASK(primask);

    // Compare ADC Values
    if (lightValue < thresholdValue) {
        roomDark = 1;
    }
    else {
        roomDark = 0;
    }
}
```

**Description**

1. Checks `adcUpdated` to determine whether new ADC measurements are available.
2. Uses `__get_PRIMASK()` to save the current interrupt mask state.
3. Temporarily disables interrupts using `__disable_irq()`.
4. Copies `lightADC` and `potentioADC` into local variables.
5. Clears `adcUpdated` after copying the values.
6. Restores the previous interrupt state using `__set_PRIMASK()`.
7. Compares the light sensor ADC value with the threshold determined by the potentiometer.
8. Sets `roomDark = 1` when the light sensor value is below the threshold.
9. Sets `roomDark = 0` otherwise.

The critical section prevents the ADC interrupt handler from updating the shared variables during the copy operation.

**Parameter**

- None.

**Return**

- `void`: No return value.

---

### 8. Event_Process() and Bluetooth_Process()

> Processes user commands generated by the push button and Bluetooth communication.

**Code**

```c
void Event_Process(void)
{
    if (!buttonEvent) {
        return;
    }

    buttonEvent = 0;

    switch (state)
    {
        case MODE_HOME:
            Change_State(MODE_AWAY_EXIT);
            break;

        case MODE_AWAY_EXIT:
            Change_State(MODE_HOME);
            break;

        case MODE_AWAY:
            Change_State(MODE_HOME);
            break;

        case MODE_ALARM:
            break;

        default:
            break;
    }
}
```

```c
void Bluetooth_Process(void)
{
    if (!bluetoothRxFlag) {
        return;
    }

    char command;

    uint32_t primask = __get_PRIMASK();

    __disable_irq();

    command = bluetoothRxData;
    bluetoothRxFlag = 0;

    __set_PRIMASK(primask);

    switch (command)
    {
        case 'C':
            if (state == MODE_ALARM) {
                Change_State(MODE_AWAY);
            }
            break;

        case 'c':
            if (state == MODE_ALARM) {
                Change_State(MODE_AWAY);
            }
            break;

        default:
            break;
    }
}
```

**Description**

**Event_Process()**

- Checks whether a button event has been detected.
- Changes HOME to AWAY_EXIT when the button is pressed.
- Returns AWAY_EXIT or AWAY to HOME when the button is pressed.
- Ignores button input while the system is in ALARM mode.

**Bluetooth_Process()**

1. Checks `bluetoothRxFlag` for a newly received character.
2. Copies the received character from the shared variable.
3. Clears the receive flag inside a critical section.
4. Interprets the received command.
5. Changes MODE_ALARM to MODE_AWAY when the command is `C` or `c`.
6. Ignores unsupported commands.

Bluetooth commands are processed in the main loop rather than directly inside the USART interrupt handler.

**Parameter**

- None.

**Return**

- `void`: No return value.

---

### 9. Ventilation_Control()

> Automatically controls ventilation according to temperature and humidity using hysteresis thresholds.

**Code**

```c
void Ventilation_Control(void)
{
    // Ventilation Is Allowed Only in HOME
    if (state != MODE_HOME) {

        if (ventOn) {
            ventOn = 0;
            ventChanged = 1;
        }

        return;
    }

    // Check Sensor Validity
    if (!dhtValid) {
        return;
    }

    // Ventilation OFF -> ON
    if (ventOn == 0) {

        if ((temperatuer >
             TEMPERATURE_UPPER_THRESHOLDS) ||
            (humidity >
             HUMIDITY_UPPER_THRESHOLDS)) {

            ventOn = 1;
            ventChanged = 1;
        }
    }

    // Ventilation ON -> OFF
    else {

        if ((temperatuer <
             TEMPERATURE_LOWER_THRESHOLDS) &&
            (humidity <
             HUMIDITY_LOWER_THRESHOLDS)) {

            ventOn = 0;
            ventChanged = 1;
        }
    }
}
```

**Description**

1. Checks whether the current system state is MODE_HOME.
2. Disables ventilation outside HOME mode.
3. Checks `dhtValid` to ensure that valid temperature and humidity data are available.
4. Starts ventilation when the temperature exceeds 28°C OR the humidity exceeds 70%.
5. Stops ventilation only when the temperature is below 26°C AND the humidity is below 60%.
6. Sets `ventChanged = 1` whenever the ventilation state changes.

The ventilation system uses hysteresis to reduce frequent ON/OFF switching caused by small temperature or humidity fluctuations.

**Ventilation Conditions**

| Current State | Condition | Next State |
|---|---|---|
| Ventilation OFF | Temperature > 28°C OR Humidity > 70% | ON |
| Ventilation ON | Temperature < 26°C AND Humidity < 60% | OFF |
| Ventilation ON | Otherwise | Remain ON |
| Ventilation OFF | Otherwise | Remain OFF |
| Any | System leaves HOME | OFF |

**Parameter**

- None.

**Return**

- `void`: No return value.

---

### 10. Motor_Control() and Servo_setAngle()

> Controls the ventilation fan and servo motor according to the ventilation state.

**Code**

```c
void Motor_Control(void)
{
    // Update Only When Ventilation State Changes
    if (ventOn == lastVentOn) {
        return;
    }

    if (ventOn) {

        // Fan ON
        PWM_duty(
            VENTILATION_PWM_PIN,
            FAN_ON_DUTY
        );

        // Window OPEN
        Servo_setAngle(SERVO_OPEN_ANGLE);
    }
    else {

        // Fan OFF
        PWM_duty(VENTILATION_PWM_PIN, 0.0f);

        // Window CLOSE
        Servo_setAngle(SERVO_CLOSE_ANGLE);
    }

    lastVentOn = ventOn;
}
```

```c
void Servo_setAngle(int angle)
{
    // Limit Servo Angle
    if (angle < SERVO_MIN) {
        angle = SERVO_MIN;
    }

    if (angle > SERVO_MAX) {
        angle = SERVO_MAX;
    }

    // Convert Angle to Pulse Width
    uint32_t pulse_width =
        PULSE_MIN_US +
        (uint32_t)(
            angle * (PULSE_MAX_US - PULSE_MIN_US)
            / SERVO_MAX
        );

    PWM_pulsewidth_us(
        SERVO_PWM_PIN,
        pulse_width
    );
}
```

**Description**

**Motor_Control()**

1. Compares `ventOn` with `lastVentOn` to detect changes in ventilation state.
2. Returns without updating PWM when the ventilation state has not changed.
3. Sets the fan PWM duty ratio to 80% when ventilation starts.
4. Commands the servo to move to 90° to open the window.
5. Stops the fan when ventilation ends.
6. Commands the servo to move to 40° to close the window.
7. Updates `lastVentOn` after changing the motor outputs.

**Servo_setAngle()**

1. Limits the requested angle to the range of 0°–180°.
2. Converts the requested angle into a PWM pulse width.
3. Calls `PWM_pulsewidth_us()` to apply the pulse width to the servo output pin.

**Servo Pulse Width Calculation**

The pulse width is calculated using linear interpolation:

$$
PW =
PW_{min}
+
\frac{\theta}{180}
(PW_{max}-PW_{min})
$$

where:

- $PW_{min}=500\ \mu s$
- $PW_{max}=2500\ \mu s$
- $\theta$ is the requested servo angle.

For the opening angle of 90°:

$$
PW_{open}
=
500+\frac{90}{180}(2500-500)
=
1500\ \mu s
$$

For the closing angle of 40°:

$$
PW_{close}
=
500+\frac{40}{180}(2500-500)
\approx944\ \mu s
$$

The servo PWM period is 20 ms, corresponding to 50 Hz.

**Parameter**

- `angle`: Requested servo angle in degrees for `Servo_setAngle()`.

**Return**

- `void`: No return value.

---

### 11. LED_Control()

> Controls the RGB LED according to the FSM state and a priority-based lighting algorithm.

**Code**

```c
void LED_Control(void)
{
    uint8_t red = 0;
    uint8_t green = 0;
    uint8_t blue = 0;

    uint32_t now = controlTicks;

    static uint32_t ventBlinkStartTick = 0;
    static uint8_t previousVentActive = 0;

    uint8_t ventActive =
        (state == MODE_HOME && ventOn);

    if (ventActive && !previousVentActive) {
        ventBlinkStartTick = now;
    }

    previousVentActive = ventActive;

    // MODE_ALARM: Red LED Blink
    if (state == MODE_ALARM) {

        uint32_t elapsed =
            (uint32_t)(now - alarmStartTick);

        if (((elapsed / ALARM_BLINK_TICKS) % 2) == 0) {
            red = 1;
        }
    }

    // MODE_AWAY_EXIT: Yellow LED
    else if (state == MODE_AWAY_EXIT) {

        uint32_t elapsed =
            (uint32_t)(now - awayStartTick);

        if (elapsed < AWAY_YELLOW_TICKS) {
            red = 1;
            green = 1;
        }
    }

    // MODE_HOME
    else if (state == MODE_HOME) {

        // Priority 1: Ventilation
        if (ventOn) {

            uint32_t elapsed =
                (uint32_t)(now - ventBlinkStartTick);

            if (((elapsed / VENT_BLINK_TICKS) % 2) == 0) {
                green = 1;
            }
        }

        // Priority 2: Entrance Lighting
        else if (entranceLightOn) {
            red = 1;
            green = 1;
        }

        // Priority 3: Dark Room
        else if (roomDark) {
            red = 1;
            green = 1;
            blue = 1;
        }
    }

    // Update RGB Outputs
    GPIO_write(RGB_RED, red ? HIGH : LOW);
    GPIO_write(RGB_GREEN, green ? HIGH : LOW);
    GPIO_write(RGB_BLUE, blue ? HIGH : LOW);
}
```

**Description**

1. Initializes the RGB LED control variables to zero.
2. Reads `controlTicks` to calculate blinking intervals.
3. Detects the start of ventilation and records `ventBlinkStartTick`.
4. In MODE_ALARM, blinks the Red LED at 0.5-second intervals.
5. In MODE_AWAY_EXIT, activates the Yellow LED during the first 3 seconds.
6. In MODE_HOME, applies the following lighting priority:
   - Ventilation: Green LED blinking.
   - Entrance motion detection: Yellow LED.
   - Dark room: White LED.
7. Writes the final RGB output values using `GPIO_write()`.

**LED Priority**

| Priority | Condition | LED Operation |
|---|---|---|
| 1 | MODE_ALARM | Red blinking, 0.5 s interval |
| 2 | MODE_AWAY_EXIT | Yellow ON for 3 s |
| 3 | HOME + Ventilation ON | Green blinking, 1 s interval |
| 4 | HOME + PIR detection | Yellow ON for 3 s |
| 5 | HOME + Dark room | White ON |
| 6 | Otherwise | LED OFF |

The ventilation LED has a higher priority than entrance lighting during HOME mode.

Therefore, PIR motion detection does not replace the Green LED indication while ventilation is active.

In the current implementation, PIR events may still update `entranceLightOn`. However, the LED output prioritizes ventilation over entrance lighting.

**Parameter**

- None.

**Return**

- `void`: No return value.

---

### 12. LCD_Control()

> Displays the current system mode, temperature, humidity, exit countdown, and intrusion alarm on a 16×2 LCD.

**Code**

The following excerpts show the main screen selection, update conditions, and display formatting.

```c
// Determine LCD Screen
Screen currentScreen;

if (state == MODE_ALARM) {
    currentScreen = SCREEN_ALARM;
}
else if (state == MODE_AWAY_EXIT) {
    currentScreen = SCREEN_AWAY_EXIT;
}
else if (state == MODE_AWAY) {
    currentScreen = SCREEN_AWAY;
}
else if (ventOn) {
    currentScreen = SCREEN_VENTIALTION;
}
else {
    currentScreen = SCREEN_HOME;
}
```

```c
// Read Display Values
int currentTemp = dhtValid ? temperatuer : -1;
int currentHum = dhtValid ? humidity : -1;

int countdown = -1;
int alarmVisible = -1;

static int previousAlarmVisible = -1;

// Calculate Exit Countdown
if (currentScreen == SCREEN_AWAY_EXIT) {

    uint32_t elapsed =
        (uint32_t)(controlTicks - awayStartTick);

    uint32_t remainingTicks =
        (elapsed >= AWAY_DELAY_TICKS)
        ? 0
        : AWAY_DELAY_TICKS - elapsed;

    countdown = (int)((remainingTicks + 3) / 4);
}

// Calculate Alarm Blink State
if (currentScreen == SCREEN_ALARM) {

    uint32_t elapsed =
        (uint32_t)(controlTicks - alarmStartTick);

    alarmVisible = ((elapsed / 4) % 2 == 0);
}
```

```c
// Check Whether LCD Update Is Required
uint8_t needUpdate =
    (currentScreen != previousScreen);

if (currentScreen == SCREEN_HOME ||
    currentScreen == SCREEN_VENTIALTION) {

    if (currentTemp != previousTemp ||
        currentHum != previousHum) {
        needUpdate = 1;
    }
}

if (currentScreen == SCREEN_AWAY_EXIT &&
    countdown != previousCountdown) {
    needUpdate = 1;
}

if (currentScreen == SCREEN_ALARM &&
    alarmVisible != previousAlarmVisible) {
    needUpdate = 1;
}

if (!needUpdate) {
    return;
}
```

```c
// Prepare LCD Text
char line1[17];
char line2[17];
char content[32] = "";

const char *title = "";

switch (currentScreen)
{
    case SCREEN_HOME:
        title = "MODE: HOME";
        break;

    case SCREEN_VENTIALTION:
        title = "HOME (VENT)";
        break;

    case SCREEN_AWAY_EXIT:
        title = "MODE: AWAY EXIT";
        snprintf(content, sizeof(content),
                 "EXIT IN: %d s", countdown);
        break;

    case SCREEN_AWAY:
        title = "MODE: AWAY";
        snprintf(content, sizeof(content),
                 "MONITORING");
        break;

    case SCREEN_ALARM:
        title = "MODE: ALARM";

        if (alarmVisible) {
            snprintf(content, sizeof(content),
                     "INTRUDER");
        }
        break;

    default:
        break;
}

// Temperature and Humidity
if (currentScreen == SCREEN_HOME ||
    currentScreen == SCREEN_VENTIALTION) {

    if (dhtValid) {
        snprintf(content, sizeof(content),
                 "T:%02dC H:%02d%%",
                 currentTemp, currentHum);
    }
    else {
        snprintf(content, sizeof(content),
                 "T:--C H:--%%");
    }
}

// Format 16-Character LCD Lines
snprintf(line1, sizeof(line1), "%-16.16s", title);
snprintf(line2, sizeof(line2), "%-16.16s", content);

// Display LCD Contents
LCD_setCursor(0, 0);
LCD_print(line1);

LCD_setCursor(0, 1);
LCD_print(line2);
```

**Description**

1. Determines the LCD screen according to the current FSM state and ventilation status.
2. Selects `SCREEN_VENTIALTION` when ventilation is active during HOME mode.
3. Uses `dhtValid` to determine whether valid temperature and humidity measurements are available.
4. Calculates the remaining time during the 5-second AWAY_EXIT countdown.
5. Calculates the visibility of the INTRUDER message using the control timer.
6. Compares the current display information with previously displayed values.
7. Updates the LCD only when the system state, measured values, countdown, or alarm blink condition changes.
8. Uses `snprintf()` to format strings while limiting the output size.
9. Pads each LCD line to 16 characters to overwrite previously displayed characters.
10. Uses `LCD_setCursor()` and `LCD_print()` to update the two LCD rows.

**LCD Display Examples**

| Mode | LCD Line 1 | LCD Line 2 |
|---|---|---|
| HOME | MODE: HOME | T:25C H:60% |
| HOME + Ventilation | HOME (VENT) | T:29C H:75% |
| AWAY_EXIT | MODE: AWAY EXIT | EXIT IN: 5 s |
| AWAY | MODE: AWAY | MONITORING |
| ALARM | MODE: ALARM | INTRUDER |

During ALARM mode, the INTRUDER message alternates between visible and blank states at 1-second intervals.

**Parameter**

- None.

**Return**

- `void`: No return value.

---

### 13. Bluetooth_Notify()

> Transmits system state changes, ventilation status, lighting conditions, and DHT11 error messages to a Bluetooth-connected terminal using USART6.

**Code**

The following excerpts show the main notification operations.

```c
void Bluetooth_Notify(void)
{
    char message[80];

    static uint8_t firstReport = 1;
    static uint8_t previousRoomDark = 0;
    static uint32_t previousDhtErrorCount = 0;
    static SystemState previousReportedState = MODE_HOME;

    // Initial Notification
    if (firstReport) {

        snprintf(message, sizeof(message),
                 "[SYSTEM] SMART HOME READY\r\n");

        USART_write(
            USART6,
            (uint8_t *)message,
            (uint32_t)strlen(message)
        );

        stateChanged = 1;
        firstReport = 0;
    }

    // State Change Notification
    if (stateChanged) {

        if (previousReportedState == MODE_ALARM &&
            state == MODE_AWAY) {

            snprintf(message, sizeof(message),
                     "[ALARM] CLEARED\r\n");

            USART_write(
                USART6,
                (uint8_t *)message,
                (uint32_t)strlen(message)
            );
        }

        switch (state)
        {
            case MODE_HOME:
                snprintf(message, sizeof(message),
                         "[MODE] HOME\r\n");
                break;

            case MODE_AWAY_EXIT:
                snprintf(message, sizeof(message),
                         "[MODE] AWAY EXIT - 5s\r\n");
                break;

            case MODE_AWAY:
                snprintf(message, sizeof(message),
                         "[MODE] AWAY\r\n");
                break;

            case MODE_ALARM:
                snprintf(message, sizeof(message),
                         "[ALARM] INTRUDER DETECTED!\r\n");
                break;

            default:
                message[0] = '\0';
                break;
        }

        if (message[0] != '\0') {
            USART_write(
                USART6,
                (uint8_t *)message,
                (uint32_t)strlen(message)
            );
        }

        previousReportedState = state;
        stateChanged = 0;
    }

    // Remaining Sections:
    // Ventilation Status Notification
    // Light Condition Notification
    // DHT11 Error Notification
}
```

**Description**

1. Uses `firstReport` to transmit the initial system-ready message only once.
2. Uses `stateChanged` to determine whether the FSM state has changed.
3. Transmits HOME, AWAY_EXIT, AWAY, or ALARM messages according to the current system state.
4. Transmits `[ALARM] CLEARED` when the system returns from ALARM to AWAY.
5. Uses `ventChanged` to report ventilation ON and OFF events.
6. Compares `roomDark` with `previousRoomDark` to detect changes in ambient lighting conditions.
7. Reports DHT11 reading failures when `dhtErrorCount` increases.
8. Uses `snprintf()` to prepare messages in the character buffer.
9. Uses `strlen()` to calculate the number of bytes to transmit.
10. Uses `USART_write(USART6, ...)` to send messages through the Bluetooth communication interface.

Unlike the LCD, which displays the current state, Bluetooth notifications are primarily transmitted when relevant events or conditions change.

**Parameter**

- None.

**Return**

- `void`: No return value.

**Example Output**

```text
[SYSTEM] SMART HOME READY
[MODE] HOME
[LIGHT] DARK
[VENT] ON - WINDOW OPEN
[VENT] OFF - WINDOW CLOSE
[MODE] AWAY EXIT - 5s
[MODE] AWAY
[ALARM] INTRUDER DETECTED!
[ALARM] CLEARED
[MODE] AWAY
```

> The messages above illustrate possible notifications during a sequence of system events. They are not measured experimental results.

---

### 14. EXTI15_10_IRQHandler() and EXTI3_IRQHandler()

> Detects button and PIR sensor input events using external interrupts.

**Code**

```c
// Push Button Interrupt
void EXTI15_10_IRQHandler(void)
{
    if (is_pending_EXTI(PIN_BUTTON)) {

        clear_pending_EXTI(PIN_BUTTON);

        // Software Debouncing
        static uint32_t lastButtonMs = 0;
        static uint8_t firstPress = 1;

        uint32_t now = msTicks;

        if (firstPress ||
            (uint32_t)(now - lastButtonMs) >= 150) {

            buttonEvent = 1;
            lastButtonMs = now;
            firstPress = 0;
        }
    }
}
```

```c
// PIR Motion Detection Interrupt
void EXTI3_IRQHandler(void)
{
    if (is_pending_EXTI(PIR_PIN)) {

        clear_pending_EXTI(PIR_PIN);

        pirEvent = 1;
    }
}
```

**Description**

**EXTI15_10_IRQHandler()**

1. Checks whether the button interrupt pending flag is set.
2. Clears the EXTI pending flag.
3. Reads the current time using `msTicks`.
4. Applies software debouncing with a 150 ms minimum interval between accepted inputs.
5. Sets `buttonEvent = 1` when a valid button input is detected.
6. Updates `lastButtonMs` to store the latest accepted input time.

The button is configured with a pull-down resistor and rising-edge detection.

Therefore, a LOW-to-HIGH transition at PA10 generates the button interrupt.

**EXTI3_IRQHandler()**

1. Checks whether a PIR interrupt has occurred.
2. Clears the EXTI pending flag.
3. Sets `pirEvent = 1` to notify the main loop that motion has been detected.

The PIR interrupt does not directly change the FSM state.

Instead, the detected motion is interpreted by the corresponding task in `FSM_Update()`.

**Parameter**

- None. These functions are invoked automatically by their corresponding interrupt events.

**Return**

- `void`: No return value.

---

### 15. TIM1_UP_TIM10_IRQHandler() and ADC_IRQHandler()

> Provides periodic system timing and receives injected ADC conversion results.

**Code**

```c
void TIM1_UP_TIM10_IRQHandler(void)
{
    if (is_UIF(TIM1)) {

        clear_UIF(TIM1);

        controlTicks++;
    }
}
```

```c
void ADC_IRQHandler(void)
{
    if (is_ADC_JEOC()) {

        // Light Sensor: JDR1
        lightADC = JADC_read(1);

        // Potentiometer: JDR2
        potentioADC = JADC_read(2);

        adcUpdated = 1;

        clear_ADC_JEOC();
    }
}
```

**Description**

**TIM1_UP_TIM10_IRQHandler()**

1. Checks the TIM1 Update Interrupt Flag using `is_UIF(TIM1)`.
2. Clears the update flag using `clear_UIF(TIM1)`.
3. Increments `controlTicks` at each 250 ms timer update event.

The global control tick is used to manage the AWAY countdown, entrance lighting duration, and LED blinking intervals without using long blocking delays.

**ADC_IRQHandler()**

1. Checks the injected ADC conversion completion flag using `is_ADC_JEOC()`.
2. Reads the light sensor ADC value from the first injected data register.
3. Reads the potentiometer ADC value from the second injected data register.
4. Sets `adcUpdated = 1` to indicate that new measurement data is available.
5. Clears the ADC conversion completion flag.

The main loop processes these values through `JADC_Update()` rather than performing lighting decisions inside the ISR.

**Parameter**

- None.

**Return**

- `void`: No return value.

---

### 16. USART6_IRQHandler()

> Receives Bluetooth commands through USART6 and transfers the received character to the main loop.

**Code**

```c
void USART6_IRQHandler(void)
{
    // Check RXNE Flag
    if (is_USART_RXNE(USART6)) {

        // Read Received Character
        char received =
            (char)USART_read(USART6);

        // Ignore CR and LF Characters
        if (received != '\r' &&
            received != '\n') {

            bluetoothRxData = received;
            bluetoothRxFlag = 1;
        }
    }
}
```

**Description**

1. Checks the USART6 RXNE flag to determine whether a new character has been received.
2. Reads the received character using `USART_read(USART6)`.
3. Ignores carriage return (`\r`) and line feed (`\n`) characters.
4. Saves the received character in `bluetoothRxData`.
5. Sets `bluetoothRxFlag = 1` to notify the main loop.
6. Allows `Bluetooth_Process()` to interpret the command outside the interrupt handler.

The system accepts uppercase `C` and lowercase `c` to clear the intrusion alarm.

The USART6 interrupt handler only receives and stores characters, while the main loop determines whether the received command is valid.

**Parameter**

- None.

**Return**

- `void`: No return value.

---

## Flowchart

### 1. Main Program Flowchart

> Shows the overall software execution sequence, including system initialization, sensor acquisition, input processing, FSM control, and output updates.

```mermaid
flowchart TD
    A([Start]) --> B[setup]
    B --> C[Initialize lastDhtMs]
    C --> D[DHT11_Update]
    D --> E[JADC_Update]
    E --> F[Event_Process]
    F --> G[Bluetooth_Process]
    G --> H[FSM_Update]
    H --> I[Motor_Control]
    I --> J[LED_Control]
    J --> K[LCD_Control]
    K --> L[Bluetooth_Notify]
    L --> D
```

**Description**

1. Initializes all hardware peripherals through `setup()`.
2. Updates the temperature, humidity, and ADC measurements.
3. Processes the button and Bluetooth input events.
4. Executes the task corresponding to the current FSM state.
5. Updates the ventilation motor, RGB LED, and LCD.
6. Transmits Bluetooth notifications when system conditions change.
7. Repeats the procedure continuously.

Interrupt handlers operate asynchronously and provide updated event flags and sensor values to the main loop.

---

### 2. Finite State Machine (FSM) Flowchart

> Illustrates the transitions among HOME, AWAY_EXIT, AWAY, and ALARM modes according to button inputs, elapsed time, PIR detection, and Bluetooth commands.

```mermaid
flowchart TD
    A([System Start]) --> B[MODE_HOME]

    B -->|Button Press| C[MODE_AWAY_EXIT]

    C -->|Button Press| B
    C -->|5 Seconds Elapsed| D[MODE_AWAY]

    D -->|Button Press| B
    D -->|PIR Motion Detected| E[MODE_ALARM]

    E -->|Bluetooth C or c| D

    B -->|PIR Motion| F[Entrance Lighting]
    F -->|3 Seconds| B

    B -->|High Temperature or Humidity| G[Ventilation ON]
    G -->|Both Lower Conditions Met| B
```

**Description**

- The system starts in MODE_HOME.
- Pressing the button in HOME enters the 5-second AWAY_EXIT state.
- Pressing the button during AWAY_EXIT cancels the exit procedure.
- After 5 seconds, the system enters MODE_AWAY.
- Pressing the button in AWAY returns the system to HOME.
- PIR motion detection in AWAY triggers MODE_ALARM.
- The alarm remains active until the Bluetooth command `C` or `c` is received.
- In HOME, PIR detection activates entrance lighting.
- In HOME, temperature and humidity determine whether ventilation is enabled.

The entrance lighting and ventilation operations are functions within HOME mode rather than separate FSM states.

---

### 3. LED Priority Control Flowchart

> Shows how the system determines the RGB LED output according to the current FSM state and the priority of ventilation, PIR motion detection, and ambient lighting.

```mermaid
flowchart TD
    A([LED_Control]) --> B{MODE_ALARM?}

    B -->|Yes| C[Red LED Blink]
    B -->|No| D{MODE_AWAY_EXIT?}

    D -->|Yes| E{Elapsed Less Than 3s?}
    E -->|Yes| F[Yellow LED ON]
    E -->|No| G[LED OFF]

    D -->|No| H{MODE_HOME?}

    H -->|No| G
    H -->|Yes| I{Ventilation ON?}

    I -->|Yes| J[Green LED Blink]
    I -->|No| K{Entrance Light ON?}

    K -->|Yes| L[Yellow LED ON]
    K -->|No| M{Room Dark?}

    M -->|Yes| N[White LED ON]
    M -->|No| G

    C --> O[Update GPIO]
    F --> O
    G --> O
    J --> O
    L --> O
    N --> O

    O --> P([Return])
```

**Description**

1. ALARM has the highest priority and activates Red LED blinking.
2. AWAY_EXIT displays Yellow for the first 3 seconds.
3. In HOME mode, ventilation has priority over entrance lighting.
4. Green LED blinking indicates that ventilation is active.
5. If ventilation is inactive, PIR detection activates Yellow entrance lighting.
6. If neither ventilation nor entrance lighting is active, a dark-room condition activates White lighting.
7. Otherwise, all LED outputs remain OFF.

This priority structure prevents PIR detection from changing the Green ventilation indicator to Yellow during active ventilation.

---

## Summary

The Smart Home Management System integrates sensors, interrupts, timers, PWM motor control, FSM-based mode management, LCD display, and Bluetooth communication.

The system operates in four main states: HOME, AWAY_EXIT, AWAY, and ALARM.

In HOME mode, the DHT11 sensor automatically controls ventilation using hysteresis thresholds, while the ADC light sensor and PIR sensor provide automatic lighting functions. The RGB LED uses a priority-based control algorithm to prevent conflicting visual indications.

In AWAY mode, the PIR sensor monitors motion and triggers an intrusion alarm. The alarm can be cleared through Bluetooth communication using the `C` or `c` command.

Periodic TIM1 interrupts provide timing information for countdowns and LED blinking, while EXTI, ADC, and USART interrupts capture input events and measurements.

The main control logic is executed in the infinite main loop, separating interrupt handling from high-level system operations.

