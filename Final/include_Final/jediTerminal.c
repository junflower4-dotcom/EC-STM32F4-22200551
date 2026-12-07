/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Terminal Library

                   Implements non-blocking serial transmission,
                   game messages, and battle result display.
/----------------------------------------------------------------*/

#include "jediTerminal.h"

// Global Variables
static char txBuffer[TERMINAL_BUFFER_SIZE];

static uint16_t txHead = 0;       // Queue write index
static uint16_t txTail = 0;       // Queue read index

static uint32_t droppedMessages = 0;


// Terminal Initialization
void Terminal_init(void)
{
    // Save and disable interrupts
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    // Initialize USART6 for Bluetooth
    USART_init(USART6,
               TERMINAL_TX_PIN,
               TERMINAL_RX_PIN,
               TERMINAL_BAUDRATE);

    // Configure transmit-only communication
    USART6->CR1 &= ~(USART_CR1_RXNEIE | USART_CR1_RE);

    NVIC_DisableIRQ(USART6_IRQn);
    NVIC_ClearPendingIRQ(USART6_IRQn);

    // Initialize transmit buffer
    txHead = 0;
    txTail = 0;
    droppedMessages = 0;

    // Restore interrupts
    __set_PRIMASK(primask);

    // Display startup message
    Terminal_write(
        "\r\n"
        "================================\r\n"
        "       JEDI SIMULATOR\r\n"
        "================================\r\n"
        "System Initialized.\r\n"
        "Waiting for Power ON...\r\n"
    );
}


// Store Message in TX Buffer
bool Terminal_write(const char *message)
{
    if (message == NULL)
        return false;

    uint32_t length = strlen(message);

    // Calculate available buffer space
    uint32_t freeSpace =
        (txTail + TERMINAL_BUFFER_SIZE - txHead - 1)
        % TERMINAL_BUFFER_SIZE;

    // Reject messages that exceed available space
    if (length > freeSpace)
    {
        droppedMessages++;
        return false;
    }

    // Store characters in the circular buffer
    for (uint32_t i = 0; i < length; i++)
    {
        txBuffer[txHead] = message[i];

        txHead = (txHead + 1) % TERMINAL_BUFFER_SIZE;
    }

    return true;
}


// Non-blocking USART Transmission
void Terminal_update(void)
{
    // Transmit while the data register is empty
    while (txHead != txTail &&
           (USART6->SR & USART_SR_TXE))
    {
        // Send one character
        USART6->DR = (uint8_t)txBuffer[txTail];

        // Advance read index
        txTail = (txTail + 1) % TERMINAL_BUFFER_SIZE;
    }
}


// Display Current Game Mode
void Terminal_showMode(Mode_t mode)
{
    char message[TERMINAL_MESSAGE_SIZE];

    switch (mode)
    {
        case MODE_OFF:

            Terminal_write(
                "\r\n[MODE] OFF\r\n"
                "System Power OFF.\r\n"
            );

            break;


        case MODE_READY:

            Terminal_write(
                "\r\n[MODE] READY\r\n"
                "Power ON. Grip your lightsaber.\r\n"
            );

            break;


        case MODE_PLAY:

            Terminal_write(
                "\r\n[MODE] PLAY\r\n"
                "Lightsaber activated!\r\n"
                "Searching for enemy...\r\n"
            );

            break;


        case MODE_DETECTION:

            Terminal_write(
                "\r\n[MODE] DETECTION\r\n"
                "!!! ENEMY DETECTED !!!\r\n"
                "Prepare for battle!\r\n"
            );

            break;


        case MODE_BATTLE:

            snprintf(message, sizeof(message),
                     "\r\n[MODE] BATTLE\r\n"
                     "Battle Start!\r\n"
                     "Enemy HP: %lu / %lu\r\n",
                     (unsigned long)MAX_HP,
                     (unsigned long)MAX_HP);

            Terminal_write(message);

            break;


        case MODE_CLEAR:

            Terminal_write(
                "\r\n[MODE] CLEAR\r\n"
            );

            break;


        default:

            break;
    }
}


// Display Attack Result
void Terminal_showHit(Attack_t attack,
                      uint32_t damage,
                      uint32_t hp)
{
    char message[TERMINAL_MESSAGE_SIZE];
    char hpBar[TERMINAL_HP_BAR_SIZE + 1];

    const char *attackName;

    // Select attack name
    switch (attack)
    {
        case WEAK_ATTACK:

            attackName = "WEAK ATTACK";
            break;

        case STRONG_ATTACK:

            attackName = "STRONG ATTACK";
            break;

        default:

            return;
    }

    // Limit displayed HP
    if (hp > MAX_HP)
        hp = MAX_HP;

    // Calculate remaining HP percentage
    uint32_t hpPercent = (hp * 100U) / MAX_HP;

    uint32_t filled =
        (hp * TERMINAL_HP_BAR_SIZE) / MAX_HP;

    // Generate HP bar
    for (uint32_t i = 0; i < TERMINAL_HP_BAR_SIZE; i++)
    {
        if (i < filled)
            hpBar[i] = '#';
        else
            hpBar[i] = '-';
    }

    hpBar[TERMINAL_HP_BAR_SIZE] = '\0';

    // Format attack information
    snprintf(message, sizeof(message),
             "\r\n[%s] Damage: %lu\r\n"
             "Enemy HP: %lu / %lu\r\n"
             "[%s] %lu%%\r\n",
             attackName,
             (unsigned long)damage,
             (unsigned long)hp,
             (unsigned long)MAX_HP,
             hpBar,
             (unsigned long)hpPercent);

    Terminal_write(message);
}


// Display Final Battle Results
void Terminal_showClear(GameStats_t stats)
{
    char message[TERMINAL_MESSAGE_SIZE];

    // Calculate total attack count
    uint32_t totalAttacks =
        stats.weakHits + stats.strongHits;

    // Convert milliseconds to seconds
    uint32_t seconds = stats.battleTime / 1000;
    uint32_t centiseconds =
        (stats.battleTime % 1000) / 10;

    // Format final game results
    snprintf(message, sizeof(message),
             "\r\n"
             "================================\r\n"
             "          GAME CLEAR!\r\n"
             "================================\r\n"
             "Weak Attacks   : %lu\r\n"
             "Strong Attacks : %lu\r\n"
             "Total Attacks  : %lu\r\n"
             "\r\n"
             "Total Damage   : %lu\r\n"
             "Remaining HP   : %lu\r\n"
             "Battle Time    : %lu.%02lu sec\r\n"
             "Final Score    : %lu\r\n"
             "================================\r\n",
             (unsigned long)stats.weakHits,
             (unsigned long)stats.strongHits,
             (unsigned long)totalAttacks,
             (unsigned long)(MAX_HP - stats.enemyHP),
             (unsigned long)stats.enemyHP,
             (unsigned long)seconds,
             (unsigned long)centiseconds,
             (unsigned long)stats.score);

    Terminal_write(message);
}


// Get Dropped Message Count
uint32_t Terminal_getDropped(void)
{
    return droppedMessages;
}