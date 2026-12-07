#include "board.h"
#include "uart.h"
#include <string.h>

#define TX_CAPACITY 512U
static uint8_t tx[TX_CAPACITY];
static size_t head, tail;
static UART_HandleTypeDef uart;

bool uart_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();
    __HAL_RCC_USART2_CONFIG(RCC_USART2CLKSOURCE_PCLK1);
    GPIO_InitTypeDef gpio = {
        .Pin = GPIO_PIN_2 | GPIO_PIN_3, .Mode = GPIO_MODE_AF_PP,
        .Pull = GPIO_PULLUP, .Speed = GPIO_SPEED_FREQ_HIGH,
        .Alternate = GPIO_AF7_USART2
    };
    HAL_GPIO_Init(GPIOA, &gpio);
    uart.Instance = USART2;
    uart.Init.BaudRate = UART_BAUD;
    uart.Init.WordLength = UART_WORDLENGTH_8B;
    uart.Init.StopBits = UART_STOPBITS_1;
    uart.Init.Parity = UART_PARITY_NONE;
    uart.Init.Mode = UART_MODE_TX_RX;
    uart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    uart.Init.OverSampling = UART_OVERSAMPLING_16;
    return HAL_UART_Init(&uart) == HAL_OK;
}

UartRx uart_read(char *byte)
{
    const uint32_t flags = USART2->ISR;
    if (flags & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE | USART_ISR_PE)) {
        if (flags & USART_ISR_RXNE) (void)USART2->RDR;
        USART2->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NCF | USART_ICR_PECF;
        return UART_ERROR;
    }
    if (!(flags & USART_ISR_RXNE)) return UART_EMPTY;
    *byte = (char)(USART2->RDR & 0xffU);
    return UART_BYTE;
}

bool uart_send(const char *text)
{
    const size_t free_bytes = (tail + TX_CAPACITY - head - 1U) % TX_CAPACITY;
    if (strlen(text) > free_bytes) return false;
    while (*text) {
        tx[head] = (uint8_t)*text++;
        head = (head + 1U) % TX_CAPACITY;
    }
    return true;
}

void uart_service_tx(void)
{
    if (head != tail && (USART2->ISR & USART_ISR_TXE)) {
        USART2->TDR = tx[tail];
        tail = (tail + 1U) % TX_CAPACITY;
    }
}
