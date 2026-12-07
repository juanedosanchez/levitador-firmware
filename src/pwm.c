#include "board.h"
#include "pwm.h"

static TIM_HandleTypeDef timer;
static uint32_t period;

bool pwm_init(void)
{
    RCC_ClkInitTypeDef clocks;
    uint32_t latency;
    HAL_RCC_GetClockConfig(&clocks, &latency);
    const uint32_t pclk = HAL_RCC_GetPCLK1Freq();
    const uint32_t timer_clock = clocks.APB1CLKDivider == RCC_HCLK_DIV1 ? pclk : 2U * pclk;
    period = timer_clock / PWM_HZ;
    if (period == 0U || timer_clock % PWM_HZ != 0U) return false;

    __HAL_RCC_TIM2_CLK_ENABLE();
    timer.Instance = TIM2;
    timer.Init.CounterMode = TIM_COUNTERMODE_UP;
    timer.Init.Period = period - 1U;
    timer.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    TIM_OC_InitTypeDef channel = {
        .OCMode = TIM_OCMODE_PWM1, .Pulse = 0, .OCPolarity = TIM_OCPOLARITY_HIGH
    };
    if (HAL_TIM_PWM_Init(&timer) != HAL_OK ||
        HAL_TIM_PWM_ConfigChannel(&timer, &channel, TIM_CHANNEL_1) != HAL_OK ||
        HAL_TIM_PWM_Start(&timer, TIM_CHANNEL_1) != HAL_OK) return false;

    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitTypeDef gpio = {
        .Pin = PWM_PIN, .Mode = GPIO_MODE_AF_PP, .Pull = GPIO_NOPULL,
        .Speed = GPIO_SPEED_FREQ_LOW, .Alternate = GPIO_AF1_TIM2
    };
    HAL_GPIO_Init(PWM_PORT, &gpio);
    return true;
}

void pwm_set_permille(uint16_t duty)
{
    if (duty > 1000U) duty = 1000U;
    __HAL_TIM_SET_COMPARE(&timer, TIM_CHANNEL_1, (period * duty + 500U) / 1000U);
}
