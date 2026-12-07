#pragma once
#include <stdbool.h>

typedef enum { UART_EMPTY, UART_BYTE, UART_ERROR } UartRx;
bool uart_init(void);
UartRx uart_read(char *byte);
bool uart_send(const char *text);
void uart_service_tx(void);
