#pragma once
#include "stm32l4xx_hal.h"

#define UART_BAUD 115200U
#define PWM_HZ 25000U
#define PWM_PIN GPIO_PIN_0
#define PWM_PORT GPIOA
#define LED_PIN GPIO_PIN_5
#define LED_PORT GPIOA

HAL_StatusTypeDef board_clock_init(void);
void led_init(void);
void led_set(uint8_t enabled);
