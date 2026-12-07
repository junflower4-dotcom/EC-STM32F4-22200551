/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Sound Library

                   Implements DFPlayer command transmission,
                   sound playback, and command timing.
/----------------------------------------------------------------*/

#include "jediSound.h"

// Global Variables
static bool soundReady = false;

static bool commandPending = false;
static uint8_t pendingCommand = 0;
static uint16_t pendingParameter = 0;

static uint32_t lastCommandTime = 0;


// Wait for USART Flag
static bool Sound_waitFlag(uint32_t flag)
{
    uint32_t startTime = msTicks;

    while (!(USART6->SR & flag))
    {
        // Check transmission timeout
        if ((msTicks - startTime) >= SOUND_TX_TIMEOUT)
            return false;
    }

    return true;
}


// Send DFPlayer Command
static bool Sound_sendCommand(uint8_t command,
                              uint16_t parameter)
{
    uint8_t packet[10];
    uint16_t checksum = 0;

    // Build command packet
    packet[0] = 0x7E;
    packet[1] = 0xFF;
    packet[2] = 0x06;
    packet[3] = command;
    packet[4] = 0x00;
    packet[5] = (uint8_t)(parameter >> 8);
    packet[6] = (uint8_t)(parameter & 0xFF);

    // Calculate checksum
    for (uint8_t i = 1; i <= 6; i++)
    {
        checksum += packet[i];
    }

    checksum = (uint16_t)(0U - checksum);

    packet[7] = (uint8_t)(checksum >> 8);
    packet[8] = (uint8_t)(checksum & 0xFF);
    packet[9] = 0xEF;

    // Transmit command packet
    for (uint8_t i = 0; i < 10; i++)
    {
        if (!Sound_waitFlag(USART_SR_TXE))
            return false;

        USART6->DR = packet[i];
    }

    // Wait until transmission is complete
    if (!Sound_waitFlag(USART_SR_TC))
        return false;

    lastCommandTime = msTicks;

    return true;
}


// Sound Initialization
bool Sound_init(void)
{
    soundReady = false;
    commandPending = false;

    // Save and disable interrupts
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    // Initialize USART6
    USART_init(USART6,
               SOUND_TX_PIN,
               SOUND_RX_PIN,
               SOUND_BAUDRATE);

    // Configure transmit-only communication
    USART6->CR1 &= ~(USART_CR1_RXNEIE | USART_CR1_RE);

    NVIC_DisableIRQ(USART6_IRQn);
    NVIC_ClearPendingIRQ(USART6_IRQn);

    // Restore interrupts
    __set_PRIMASK(primask);

    // Wait for DFPlayer startup
    delay_ms(SOUND_BOOT_TIME);

    // Select microSD card
    if (!Sound_sendCommand(DFPLAYER_CMD_DEVICE,
                           DFPLAYER_DEVICE_SD))
        return false;

    delay_ms(200);

    // Set default volume
    if (!Sound_sendCommand(DFPLAYER_CMD_VOLUME,
                           SOUND_DEFAULT_VOLUME))
        return false;

    delay_ms(SOUND_COMMAND_GAP);

    soundReady = true;

    return true;
}


// Set Sound Volume
bool Sound_setVolume(uint8_t volume)
{
    if (!soundReady || commandPending)
        return false;

    // Limit volume range
    if (volume > SOUND_MAX_VOLUME)
        volume = SOUND_MAX_VOLUME;

    // Schedule volume command
    pendingCommand = DFPLAYER_CMD_VOLUME;
    pendingParameter = volume;
    commandPending = true;

    return true;
}


// Play Sound Effect
bool Sound_play(Sound_t sound)
{
    if (!soundReady)
        return false;

    // Check sound effect number
    if (sound < SOUND_IGNITION ||
        sound > SOUND_CLEAR)
        return false;

    // Schedule latest playback command
    pendingCommand = DFPLAYER_CMD_PLAY;
    pendingParameter = (uint16_t)sound;
    commandPending = true;

    return true;
}


// Stop Sound Playback
void Sound_stop(void)
{
    if (!soundReady)
        return;

    // Replace pending command with STOP
    pendingCommand = DFPLAYER_CMD_STOP;
    pendingParameter = 0;
    commandPending = true;
}


// Update Sound Control
void Sound_update(void)
{
    if (!soundReady || !commandPending)
        return;

    // Maintain minimum command interval
    if ((msTicks - lastCommandTime) < SOUND_COMMAND_GAP)
        return;

    // Transmit pending command
    if (!Sound_sendCommand(pendingCommand,
                           pendingParameter))
    {
        soundReady = false;
    }

    // Clear pending command
    commandPending = false;
}


// Check Sound Driver State
bool Sound_isReady(void)
{
    return soundReady;
}