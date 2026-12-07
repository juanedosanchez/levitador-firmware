# Firmware de banco del levitador

Proyecto PlatformIO para Nucleo-L476RG y STM32Cube HAL. Abre esta carpeta como proyecto o ejecuta `pio run` desde aquí. Para grabar la placa por el conector USB del ST-LINK, usa `pio run -t upload`. El modo de banco se prueba con la etapa de potencia desconectada.

| Función | Conexión |
|---|---|
| UART | USART2, PA2 TX y PA3 RX, por el puerto virtual del ST-LINK, 115200 8N1 |
| LED LD2 | PA5, activo en alto e integrado en la Nucleo |
| OLED | I²C1: D15 (PB8) SCL, D14 (PB9) SDA, 3V3 y GND. Dirección detectada 0x3C. |
| PWM | A0 (PA0), TIM2_CH1 AF1. Punta del instrumento en A0 y masa en GND |

Cierra el monitor serie antes de conectar el simulador en Chrome. Usa `POS,{mm}`, 115200 baudios y LF. El PWM sale a 25 kHz y el LED LD2 indica si la posición reportada está dentro de la banda de estabilidad de banco.

Consulta el [contrato de drivers y protocolo](docs/drivers.md) y la [guía de pruebas](docs/pruebas.md).

[Presentación HTML con simulador integrado](docs/presentacion-levitador.html) · Abre el archivo en Chrome de escritorio para usar el simulador y el puerto serie.
