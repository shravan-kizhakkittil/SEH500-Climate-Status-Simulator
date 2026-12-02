
#include <stdio.h>
#include <stdint.h>

#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "fsl_debug_console.h"

/* ============================================================
 * GNU Assembly function declarations
 * ============================================================ */

extern uint32_t ASM_GetNextStatus(uint32_t currentStatus);
extern uint32_t ASM_GetBlinkInterval(uint32_t status);
extern uint32_t ASM_IsValidStatus(uint32_t status);

extern uint32_t ASM_GetLedMask(uint32_t status,
                               uint32_t blinkState);

extern uint32_t ASM_ShouldToggleBlink(uint32_t currentTime,
                                      uint32_t previousTime,
                                      uint32_t interval);

extern uint32_t ASM_UpdateChangeCount(uint32_t oldStatus,
                                      uint32_t newStatus,
                                      uint32_t currentCount);

extern uint32_t ASM_ParseCommand(const char *command);


/* ============================================================
 * Climate status definitions
 * ============================================================ */

#define STATUS_NORMAL       0U
#define STATUS_WARNING      1U
#define STATUS_CRITICAL     2U

#define COMMAND_STATUS      0U
#define COMMAND_NORMAL      1U
#define COMMAND_WARNING     2U
#define COMMAND_CRITICAL    3U
#define COMMAND_INVALID     255U

#define COMMAND_BUFFER_SIZE 32U


/* ============================================================
 * Global variables
 * ============================================================ */

/* Button event flag */
volatile uint8_t sw2Pressed = 0U;

/* Serial command buffer */
char commandBuffer[COMMAND_BUFFER_SIZE];

uint8_t commandIndex = 0U;
uint8_t commandOverflow = 0U;

/* Current climate status */
uint8_t climateStatus = STATUS_NORMAL;

/* Number of actual status changes */
uint32_t statusChangeCount = 0U;

/* SysTick timing variables */
volatile uint32_t systemMilliseconds = 0U;

uint32_t lastBlinkTime = 0U;

uint8_t ledBlinkState = 1U;


/* ============================================================
 * Return the name of a climate status
 * ============================================================ */

const char *GetStatusName(uint8_t status)
{
    if (status == STATUS_NORMAL)
    {
        return "NORMAL";
    }
    else if (status == STATUS_WARNING)
    {
        return "WARNING";
    }
    else if (status == STATUS_CRITICAL)
    {
        return "CRITICAL";
    }

    return "UNKNOWN";
}


/* ============================================================
 * Update RGB LEDs using the Assembly-generated LED mask
 *
 * Assembly mask:
 * Bit 0 = Red
 * Bit 1 = Green
 * Bit 2 = Blue
 * ============================================================ */

void UpdateLEDs(void)
{
    uint32_t ledMask;

    /* Calculate the required LED output in Assembly */
    ledMask = ASM_GetLedMask(climateStatus, ledBlinkState);

    /* Turn all LEDs OFF before applying the new output */
    LED_RED_OFF();
    LED_GREEN_OFF();
    LED_BLUE_OFF();

    /* Apply the red LED output */
    if ((ledMask & 1U) != 0U)
    {
        LED_RED_ON();
    }

    /* Apply the green LED output */
    if ((ledMask & 2U) != 0U)
    {
        LED_GREEN_ON();
    }

    /* Apply the blue LED output */
    if ((ledMask & 4U) != 0U)
    {
        LED_BLUE_ON();
    }
}


/* ============================================================
 * Change climate status
 * ============================================================ */

void SetClimateStatus(uint8_t newStatus)
{
    /* Validate status using GNU Assembly */
    if (ASM_IsValidStatus(newStatus) == 0U)
    {
        return;
    }

    /* Calculate the updated counter using GNU Assembly */
    statusChangeCount =
        ASM_UpdateChangeCount(climateStatus,
                              newStatus,
                              statusChangeCount);

    /* Only update the system when the status changes */
    if (newStatus != climateStatus)
    {
        climateStatus = newStatus;

        /* Reset blinking for the new status */
        lastBlinkTime = systemMilliseconds;
        ledBlinkState = 1U;

        /* Update the RGB LED */
        UpdateLEDs();

        PRINTF("Current Status: %s\r\n",
               GetStatusName(climateStatus));

        PRINTF("Status Change Count: %u\r\n",
               (unsigned int)statusChangeCount);
    }
    else
    {
        PRINTF("Already in %s status.\r\n",
               GetStatusName(climateStatus));

        PRINTF("Status Change Count: %u\r\n",
               (unsigned int)statusChangeCount);
    }
}


/* ============================================================
 * Process a completed serial command
 * ============================================================ */

void ProcessSerialCommand(void)
{
    uint32_t commandCode;

    /* Terminate the command string */
    commandBuffer[commandIndex] = '\0';

    if (commandOverflow == 1U)
    {
        PRINTF("Error: Command too long.\r\n");
    }
    else
    {
        /* Identify the command using GNU Assembly */
        commandCode = ASM_ParseCommand(commandBuffer);

        switch (commandCode)
        {
            case COMMAND_STATUS:

                /* Display current status without changing it */
                PRINTF("Current Status: %s\r\n",
                       GetStatusName(climateStatus));

                PRINTF("Status Change Count: %u\r\n",
                       (unsigned int)statusChangeCount);

                break;

            case COMMAND_NORMAL:

                SetClimateStatus(STATUS_NORMAL);
                break;

            case COMMAND_WARNING:

                SetClimateStatus(STATUS_WARNING);
                break;

            case COMMAND_CRITICAL:

                SetClimateStatus(STATUS_CRITICAL);
                break;

            default:

                PRINTF("Invalid command: %s\r\n", commandBuffer);

                PRINTF("Available commands:\r\n");
                PRINTF("status\r\n");
                PRINTF("set normal\r\n");
                PRINTF("set warning\r\n");
                PRINTF("set critical\r\n");

                break;
        }
    }

    /* Reset the command buffer */
    commandIndex = 0U;
    commandOverflow = 0U;
}


/* ============================================================
 * Read serial input without blocking the main loop
 * ============================================================ */

void ReadSerialCommand(void)
{
    char receivedChar;

    /* Read all currently available characters */
    while (DbgConsole_TryGetchar(&receivedChar) == kStatus_Success)
    {
        /* Process command when Enter is pressed */
        if ((receivedChar == '\r') || (receivedChar == '\n'))
        {
            PUTCHAR('\r');
            PUTCHAR('\n');

            /* Ignore empty lines */
            if ((commandIndex > 0U) || (commandOverflow == 1U))
            {
                ProcessSerialCommand();
            }
        }

        /* Handle backspace */
        else if ((receivedChar == '\b') || (receivedChar == 127))
        {
            if (commandIndex > 0U)
            {
                commandIndex--;

                PUTCHAR('\b');
                PUTCHAR(' ');
                PUTCHAR('\b');
            }
        }

        /* Accept printable characters */
        else if ((receivedChar >= 32) && (receivedChar <= 126))
        {
            if (commandIndex < (COMMAND_BUFFER_SIZE - 1U))
            {
                commandBuffer[commandIndex] = receivedChar;
                commandIndex++;

                /* Echo typed character */
                PUTCHAR(receivedChar);
            }
            else
            {
                commandOverflow = 1U;
            }
        }
    }
}


/* ============================================================
 * Update non-blocking LED blinking
 * ============================================================ */

void UpdateBlinking(void)
{
    uint32_t currentTime;
    uint32_t blinkInterval;
    uint32_t shouldToggle;

    currentTime = systemMilliseconds;

    /* Get blinking interval from GNU Assembly */
    blinkInterval = ASM_GetBlinkInterval(climateStatus);

    /* NORMAL does not require blinking */
    if (blinkInterval == 0U)
    {
        return;
    }

    /* Check elapsed time using GNU Assembly */
    shouldToggle =
        ASM_ShouldToggleBlink(currentTime,
                              lastBlinkTime,
                              blinkInterval);

    if (shouldToggle == 1U)
    {
        lastBlinkTime = currentTime;

        /* Switch LED between ON and OFF */
        ledBlinkState = !ledBlinkState;

        /* Apply the new LED output */
        UpdateLEDs();
    }
}


/* ============================================================
 * SW2 GPIO interrupt handler
 * ============================================================ */

void PORTC_IRQHandler(void)
{
    GPIO_PortClearInterruptFlags(
        BOARD_SW2_GPIO,
        1U << BOARD_SW2_GPIO_PIN
    );

    /* Set event flag for processing in main loop */
    sw2Pressed = 1U;
}


/* ============================================================
 * Configure SysTick for a 1 millisecond interrupt
 * ============================================================ */

void SysTick_Init(void)
{
    SysTick->LOAD = (SystemCoreClock / 1000U) - 1U;

    SysTick->VAL = 0U;

    SysTick->CTRL =
        SysTick_CTRL_CLKSOURCE_Msk |
        SysTick_CTRL_TICKINT_Msk |
        SysTick_CTRL_ENABLE_Msk;
}


/* ============================================================
 * SysTick interrupt handler
 * ============================================================ */

void SysTick_Handler(void)
{
    systemMilliseconds++;
}


/* ============================================================
 * Main program
 * ============================================================ */

int main(void)
{
    /* Initialize board hardware */
    BOARD_InitBootPins();
    BOARD_InitButtonsPins();
    BOARD_InitLEDsPins();

    /* Initialize the system clock */
    BOARD_InitBootClocks();

    /* Start the 1 millisecond SysTick timer */
    SysTick_Init();

    /* Initialize configured peripherals */
    BOARD_InitBootPeripherals();

#ifndef BOARD_INIT_DEBUG_CONSOLE_PERIPHERAL
    BOARD_InitDebugConsole();
#endif

    /* Initialize all three LEDs and turn them OFF */
    LED_RED_INIT(LOGIC_LED_OFF);
    LED_GREEN_INIT(LOGIC_LED_OFF);
    LED_BLUE_INIT(LOGIC_LED_OFF);

    /* Clear any pending SW2 interrupt */
    GPIO_PortClearInterruptFlags(
        BOARD_SW2_GPIO,
        1U << BOARD_SW2_GPIO_PIN
    );

    /* Enable SW2 interrupt */
    EnableIRQ(BOARD_SW2_IRQ);

    /* Display startup message */
    PRINTF("Climate Status Simulator Started!\r\n");

    /* Start in NORMAL status */
    UpdateLEDs();

    PRINTF("Current Status: NORMAL\r\n");
    PRINTF("Status Change Count: 0\r\n");

    PRINTF("Available commands:\r\n");
    PRINTF("status\r\n");
    PRINTF("set normal\r\n");
    PRINTF("set warning\r\n");
    PRINTF("set critical\r\n");

    /* Main program loop */
    while (1)
    {
        /* Continuously update LED blinking */
        UpdateBlinking();

        /* Read incoming serial commands */
        ReadSerialCommand();

        /* Check whether SW2 has been pressed */
        if (sw2Pressed == 1U)
        {
            /* Clear the button event flag */
            sw2Pressed = 0U;

            /* Calculate next status using GNU Assembly */
            uint8_t nextStatus =
                (uint8_t)ASM_GetNextStatus(climateStatus);

            /* Change status using common function */
            SetClimateStatus(nextStatus);
        }
    }

    return 0;
}
