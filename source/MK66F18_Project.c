/*
 * Copyright 2016-2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file MK66F18_Project.c
 * @brief Energy-Saving Light Timer.
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "board.h"
#include "clock_config.h"
#include "fsl_debug_console.h"
#include "fsl_gpio.h"
#include "fsl_pit.h"
#include "fsl_port.h"
#include "fsl_uart.h"
#include "peripherals.h"
#include "pin_mux.h"

/* Keep these fields in the same order as the offsets in light_timer.S. */
typedef struct {
    uint32_t startTick;
    uint32_t onSince;
    uint32_t timeoutTicks;
    uint32_t completedOnTicks;
    uint32_t lightOn;
} LightTimer;

uint32_t light_timer_remaining(uint32_t now, uint32_t start, uint32_t timeout);
uint32_t light_timer_total_on(uint32_t now, uint32_t onSince, uint32_t completed);
void light_timer_start(LightTimer *timer, uint32_t now, uint32_t timeout);
uint32_t light_timer_expire(LightTimer *timer, uint32_t now);

volatile uint32_t timerTicks = 0U;

void PIT_CHANNEL_0_IRQHANDLER(void)
{
    PIT_ClearStatusFlags(PIT, kPIT_Chnl_0, kPIT_TimerFlag);
    timerTicks++;
    __DSB();
}


uint32_t light_timer_parse_timeout(const char *text);

int main(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();

#ifndef BOARD_INIT_DEBUG_CONSOLE_PERIPHERAL
    BOARD_InitDebugConsole();
#endif

    const gpio_pin_config_t buttonConfig = {
        .pinDirection = kGPIO_DigitalInput,
        .outputLogic = 0U
    };

    const port_pin_config_t buttonPinConfig = {
        .pullSelect = kPORT_PullUp,
        .mux = kPORT_MuxAsGpio
    };

    /* Enable the ports for SW2 and the red LED. */
    CLOCK_EnableClock(kCLOCK_PortD);
    CLOCK_EnableClock(kCLOCK_PortC);

    /* The red LED is active-low, so an output of 1 starts it off. */
    LED_RED_INIT(1U);
    PORT_SetPinMux(BOARD_LED_RED_GPIO_PORT, BOARD_LED_RED_GPIO_PIN,
                   kPORT_MuxAsGpio);

    PORT_SetPinConfig(BOARD_SW2_PORT, BOARD_SW2_PIN, &buttonPinConfig);
    GPIO_PinInit(BOARD_SW2_GPIO, BOARD_SW2_PIN, &buttonConfig);

    LightTimer timer = {0};
    uint32_t configuredTimeoutTicks = 10U;

    /* Start the program with SW2 released. */
    const uint32_t releasedReading =
        GPIO_PinRead(BOARD_SW2_GPIO, BOARD_SW2_PIN);
    uint32_t previousReading = releasedReading;

    UART_Type *const consoleUart = (UART_Type *)BOARD_DEBUG_UART_BASEADDR;
    char command[16];
    size_t commandLength = 0U;

    PRINTF("UART ready. Type STATUS or SET 10 and press Enter.\r\n");

    while (1) {
        uint32_t reading = GPIO_PinRead(BOARD_SW2_GPIO, BOARD_SW2_PIN);

        /* Start a countdown only when SW2 changes from released to pressed. */
        if (previousReading == releasedReading && reading != releasedReading) {
            light_timer_start(&timer, timerTicks, configuredTimeoutTicks);
            LED_RED_ON();
        }
        previousReading = reading;

        /* Assembly returns 1 when C needs to turn off the LED. */
        if (light_timer_expire(&timer, timerTicks) != 0U) {
            LED_RED_OFF();
        }

        /* Read a byte only when one is available. */
        if ((UART_GetStatusFlags(consoleUart) & kUART_RxDataRegFullFlag) != 0U) {
            char received = (char)UART_ReadByte(consoleUart);

            if (received == '\r' || received == '\n') {
                if (commandLength == sizeof command) {
                    PRINTF("Command too long\r\n");
                } else if (commandLength > 0U) {
                    command[commandLength] = '\0';

                    if (strcmp(command, "STATUS") == 0) {
                        uint32_t now = timerTicks;
                        uint32_t remaining = 0U;
                        uint32_t totalOnTicks = timer.completedOnTicks;

                        if (timer.lightOn != 0U) {
                            remaining = light_timer_remaining(
                                now, timer.startTick, timer.timeoutTicks);
                            totalOnTicks = light_timer_total_on(
                                now, timer.onSince, timer.completedOnTicks);
                        }

                        PRINTF("LED %s | Remaining: %u s\r\n",
                               timer.lightOn != 0U ? "ON" : "OFF",
                               (unsigned int)remaining);
                        PRINTF("Total LED on-time: %u s\r\n",
                               (unsigned int)totalOnTicks);
                    }  else if (strncmp(command, "SET ", 4U) == 0) {
                        uint32_t seconds = light_timer_parse_timeout(command + 4);

                        if (seconds != 0U) {
                            configuredTimeoutTicks = seconds;
                            PRINTF("Timeout set to %u s for the next SW2 press.\r\n",
                                   (unsigned int)configuredTimeoutTicks);
                        } else {
                            PRINTF("Use SET followed by a number from 1 to 60.\r\n");
                        }
                    } else {
                        PRINTF("Unknown command. Try STATUS or SET 10.\r\n");
                    }
                }

                commandLength = 0U;
            } else if (commandLength < sizeof command - 1U) {
                command[commandLength++] = received;
            } else {
                /* Mark the command too long and wait for Enter. */
                commandLength = sizeof command;
            }
        }
    }
}
