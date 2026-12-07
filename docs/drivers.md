# Referencia de drivers y protocolo

La configuración de placa y SysTick viven en `board.c` y `board.h`. Después de `HAL_Init()`, llama a `board_clock_init()` para seleccionar HSI de 16 MHz y configurar APB1. `SysTick_Handler()` incrementa el tick de HAL cada 1 ms. Conserva este orden antes de inicializar los periféricos.

| Driver | API | Recurso reservado |
|---|---|---|
| UART | `include/uart.h` | USART2, PA2 TX, PA3 RX, AF7, puerto virtual del ST-LINK |
| PWM | `include/pwm.h` | TIM2 CH1, PA0 (A0), AF1 |
| LD2 | `include/board.h` | PA5, activo en alto |
| OLED | `include/oled.h` | I²C1, PB8 (D15/SCL), PB9 (D14/SDA), AF4, IRQ de evento y error |

## USART2

`uart_init()` configura GPIO, reloj y HAL. Este módulo es dueño de USART2. Llama sus funciones desde el bucle principal después de inicializar el reloj de la placa.

- `uart_read(&byte)` devuelve de inmediato `UART_EMPTY`, `UART_BYTE` o `UART_ERROR`. Solo escribe en el argumento al devolver un byte. Lee RDR y limpia los indicadores de error cuando corresponde.
- `uart_send(text)` copia un mensaje terminado en NUL a una cola circular de 511 bytes útiles. Devuelve falso si el mensaje completo no cabe. El llamador puede reutilizar el origen después de la llamada.
- `uart_service_tx()` entrega como máximo un byte al registro TDR si TXE lo permite. Hay que llamar al servicio en cada iteración. No usar retardos ni impresión síncrona en el mismo bucle. Si el intervalo de sondeo RX supera el tiempo entre caracteres bajo tráfico continuo (~87 µs a 115200 8N1), puede haber overrun. Para cargas mayores, se puede sustituir el transporte por RX con interrupción o DMA conservando el protocolo.
- Ante un error UART, un byte de control inválido o más de 31 caracteres, la aplicación descarta hasta CR o LF. Si la cola TX se llena, descarta el mensaje completo y aumenta el contador `dropped`.

## PWM

`pwm_init()` reserva TIM2 CH1 y configura PA0. Calcula el reloj TIM2 desde APB1 y exige un divisor exacto para 25 kHz. Con HSI de 16 MHz y prescalador de cero, el temporizador cuenta 640 ticks por período. El duty inicial es cero.

`pwm_set_permille(duty)` requiere una inicialización exitosa. Acepta de 0 a 1000 milésimas de período y limita valores mayores. Actualiza CCR1. El hardware genera los flancos y aplica el nuevo CCR en el límite de período mediante el preload del canal configurado por HAL. Esta salida es de banco.

## GPIO del LED LD2

`led_init()` configura PA5 como salida push-pull activa en alto y arranca apagado. `led_set(0)` apaga y cualquier otro valor enciende. La temporización pertenece a la aplicación. LD2 está integrado en la Nucleo.

## Protocolo y coordinación

`POS,11.50` seguido de LF, CRLF o CR se interpreta como 11500 µm. Se aceptan 1 a 20 mm inclusive con hasta tres decimales. Una entrada válida recibe `ACK,POS`. Una posición inválida recibe `ERR,POS`. Una trama descartada recibe `ERR,FRAME`. La última muestra válida se conserva hasta que llegue una nueva o venza su vigencia para las salidas.

`STAT,ms,actualizaciones,pos_um,estado,duty_permille,dropped` sale cada 200 ms nominales. El tiempo proviene de SysTick y el duty reportado es la consigna entregada al driver, redondeada después a ticks por el PWM. La actualización cooperativa se programa cada 10 ms. Si una iteración se retrasa, se ejecuta una sola actualización y el contador aumenta una vez.

`WAIT` y `STALE` apagan el LED y ponen el duty en cero. `MOVING` alterna el LED cada 250 ms. `STABLE` deja el LED fijo. Entra en STABLE tras 500 ms dentro de ±0,3 mm de 10 mm y sale al superar ±0,5 mm. Una muestra sigue vigente durante 1500 ms. La posición mapea linealmente a una consigna de duty de 10 a 90 %. Estos valores son para el banco.

## Pantalla OLED por I²C1

La prueba de arranque usa D15/PB8 (SCL), D14/PB9 (SDA) y GND común. Alimenta el módulo por 3V3 si admite esa tensión. El bus usa salidas de drenador abierto y requiere pull-ups a 3V3. Usa las resistencias del módulo si ya están presentes.

`oled_probe()` prueba 0x3C y 0x3D y, si hay respuesta, inicializa y limpia la pantalla SSD1306 de 128×64. La llamada se ejecuta solo durante el arranque y usa tiempos de espera acotados. El firmware informa `OLED,NOT_FOUND`, `OLED,I2C_INIT_ERROR`, o dirección y resultado de escritura. `READY` confirma que el módulo aceptó la inicialización. Cada 200 ms, `oled_show()` prepara tres filas con posición, estado y consigna, usando guiones para la posición en WAIT y STALE. `oled_service()` avanza las transferencias de comando y datos con interrupciones I²C1. Una transferencia en curso conserva sus buffers y aplaza el siguiente refresco.

### Integración y diagnóstico

| Síntoma o resultado | Interpretación y comprobación |
|---|---|
| `OLED,0x3C,READY` o `OLED,0x3D,READY` | Dirección de 7 bits. El controlador respondió a la secuencia de arranque. `0x78` y `0x7A` son sus direcciones de escritura desplazadas, las que recibe STM32 HAL. |
| `OLED,NOT_FOUND` | Revisar 3V3, GND, SCL/SDA y pull-ups. Abrir el puerto serie antes de reiniciar la placa para capturar el mensaje. |
| `OLED,I2C_INIT_ERROR` o `WRITE_ERROR` | Comprobar reloj, bus y compatibilidad SSD1306. La demo sigue con UART, LD2 y PWM. |
| La pantalla conserva el cuadro anterior | Durante la operación se descarta el refresco si HAL devuelve un error y se intenta actualizar en el siguiente período. Un bus atascado puede dejar la pantalla congelada. Revisar cables y reiniciar. |

El módulo usa tres buffers de fila y un buffer de comando estáticos. Llama a las tres funciones públicas desde el hilo principal. El búfer queda reservado desde `oled_show()` hasta que terminan las transferencias. Conserva `I2C1_EV_IRQHandler` y `I2C1_ER_IRQHandler` al reutilizar el driver. La temporización I²C se calculó para PCLK1 a 16 MHz. Si se cambia el reloj, recalcular `Timing` y verificar SCL.

### Ejemplo de servicio

El arranque real está en `src/main.c`. Encadena los servicios sin retardos. El código de aplicación conserva la temporización y el parser.

```c
/* Tras HAL_Init y board_clock_init, inicializar LED, UART y PWM. */
uart_send(oled_probe());
for (;;) {
    /* Leer UART y aplicar la última muestra válida según la aplicación. */
    uart_service_tx();
    oled_service();
    /* Cada 200 ms, solicitar oled_show(pos_um, estado, duty_permille). */
}
```

Para reutilizar PWM, llama a `pwm_set_permille(500)` después de verificar que `pwm_init()` devuelva true. Espera 50 % en A0. Para UART, conserva los 115200 baudios, 8 bits, sin paridad y un bit de parada mientras uses el simulador. El transporte y el parser POS pueden reutilizarse por separado.
