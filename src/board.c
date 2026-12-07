#include "board.h"

HAL_StatusTypeDef board_clock_init(void)
{
    RCC_OscInitTypeDef oscillator = {
        .OscillatorType = RCC_OSCILLATORTYPE_HSI,
        .HSIState = RCC_HSI_ON,
        .HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT
    };
    oscillator.PLL.PLLState = RCC_PLL_NONE;
    if (HAL_RCC_OscConfig(&oscillator) != HAL_OK) return HAL_ERROR;

    RCC_ClkInitTypeDef clock = {
        .ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                     RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2,
        .SYSCLKSource = RCC_SYSCLKSOURCE_HSI,
        .AHBCLKDivider = RCC_SYSCLK_DIV1,
        .APB1CLKDivider = RCC_HCLK_DIV1,
        .APB2CLKDivider = RCC_HCLK_DIV1
    };
    return HAL_RCC_ClockConfig(&clock, FLASH_LATENCY_0);
}

void led_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    led_set(0);
    GPIO_InitTypeDef gpio = {
        .Pin = LED_PIN, .Mode = GPIO_MODE_OUTPUT_PP,
        .Pull = GPIO_NOPULL, .Speed = GPIO_SPEED_FREQ_LOW
    };
    HAL_GPIO_Init(LED_PORT, &gpio);
}

void led_set(uint8_t enabled)
{
    HAL_GPIO_WritePin(LED_PORT, LED_PIN, enabled ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void SysTick_Handler(void)
{
    HAL_IncTick();
}
