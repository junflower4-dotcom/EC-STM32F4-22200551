/*----------------------------------------------------------------\
@ Embedded Controller by Young-Keun Kim - Handong Global University
Author           : [Yejun Lee, Jueon Moon]
Created          : 07-12-2026
Modified         : 07-12-2026
Language/ver     : C in VS Code

Description      : Jedi Simulator - Communication Protocol

                   Implements USART communication, interrupt-based
                   reception, message buffering, and error handling.
/----------------------------------------------------------------*/

#include "jediProtocol.h"

// Global Variables
// Circular receive queue
static char rxQueue[PROTOCOL_QUEUE_SIZE][PROTOCOL_MAX_LEN];

static volatile uint8_t head = 0;   // Queue write index
static volatile uint8_t tail = 0;   // Queue read index

static uint8_t rxIndex = 0;         // Current character index
static uint8_t discard = 0;         // Invalid message flag

// Protocol Initialization
void Protocol_init(void)
{
    // Save interrupt masking state
    uint32_t primask = __get_PRIMASK();

    // Disable interrupts during initialization
    __disable_irq();

    // Initialize receive queue
    head = 0;
    tail = 0;
    rxIndex = 0;
    discard = 0;

    // Initialize USART1: TX = PA9, RX = PA10
    USART_init(USART1, PA_9, PA_10, MCU_BAUDRATE);

    // Enable RXNE interrupt
    USART1->CR1 |= USART_CR1_RXNEIE;

    // Configure NVIC
    NVIC_SetPriority(USART1_IRQn, 1);
    NVIC_ClearPendingIRQ(USART1_IRQn);
    NVIC_EnableIRQ(USART1_IRQn);

    // Restore interrupt masking state
    __set_PRIMASK(primask);
}

// Message transmission
void Protocol_send(const char *message)
{
    // Transmit each character until the null terminator
    while (*message != '\0')
    {
        // Wait until the transmit data register is empty
        while (!(USART1->SR & USART_SR_TXE));

        // Transmit one character
        USART1->DR = (uint8_t)*message;

        // Move to the next character
        message++;
    }

    // Wait until the transmit data register is empty
    while (!(USART1->SR & USART_SR_TXE));

    // Append the message delimiter
    USART1->DR = '\n';
}


// Receive One Byte
void Protocol_receiveByte(uint8_t data)
{
    // Ignore carriage return
    if (data == '\r')
        return;

    // Check end of message
    if (data == '\n')
    {
        // Accept valid and nonempty messages
        if (!discard && rxIndex > 0)
        {
            // Calculate the next queue index
            uint8_t next;

            next = (head + 1) % PROTOCOL_QUEUE_SIZE;

            // Check whether the queue is full
            if (next != tail)
            {
                // Terminate the received string
                rxQueue[head][rxIndex] = '\0';

                // Ensure memory access ordering
                __DMB();

                // Advance the write index
                head = next;
            }
        }

        // Reset for the next message
        rxIndex = 0;
        discard = 0;

        return;
    }

    // Ignore invalid messages until the next newline
    if (discard)
        return;

    // Reject non-printable ASCII characters
    if (data < 32 || data > 126)
    {
        discard = 1;
        return;
    }

    // Store the received character
    if (rxIndex < PROTOCOL_MAX_LEN - 1)
    {
        rxQueue[head][rxIndex++] = (char)data;
    }
    else
    {
        // Prevent buffer overflow
        discard = 1;
    }
}

// Read Completed Message
uint8_t Protocol_read(char *message)
{
    // Return 0 if the queue is empty
    if (head == tail)
        return 0;

    // Ensure memory access ordering
    __DMB();

    // Copy the message to a buffer of at least 64 bytes
    strcpy(message, rxQueue[tail]);

    // Complete the copy before releasing the queue slot
    __DMB();

    // Advance the read index
    tail = (tail + 1) % PROTOCOL_QUEUE_SIZE;

    // Return 1 if a message is available and copied
    return 1;
}

// Receive Error Handling
void Protocol_rxError(void)
{
    // Reset the current character index
    rxIndex = 0;

    // Discard the corrupted message
    discard = 1;
}

// USART1 Interrupt Handler
void USART1_IRQHandler(void)
{
    // Read USART status register
    uint32_t status = USART1->SR;

    // Check USART reception errors
    if (status & (USART_SR_ORE |
                  USART_SR_FE  |
                  USART_SR_NE  |
                  USART_SR_PE))
    {
        // Clear error flags by reading SR followed by DR
        (void)USART1->DR;

        // Discard the corrupted message
        Protocol_rxError();

        return;
    }

    // Check RXNE flag
    if (status & USART_SR_RXNE)
    {
        // Read the received byte and clear RXNE
        uint8_t data = (uint8_t)USART1->DR;

        // Process the received byte
        Protocol_receiveByte(data);
    }
}