# Pruebas de demostración

| Requisito | Procedimiento | Resultado esperado |
|---|---|---|
| Entrada → salidas | Enviar 10 mm a 10 muestras/s, esperar 500 ms y después mantener +1,5 mm | ACK y STAT. LED fijo al centro y parpadeo tras el cambio. A0 conserva la frecuencia y cambia de duty |
| Concurrencia | Con muestras recientes, detener el envío continuo y enviar una trama en dos partes inmediatamente | Durante los 750 ms entre fragmentos se reciben STAT con contador creciente. La posición nueva aparece después del ACK |
| Valor fuera de rango | Enviar `POS,21.00` con terminación de línea | ERR,POS. La posición y su PWM conservan el último valor válido mientras la muestra siga vigente |
| Pérdida de entrada | Dejar de enviar posiciones durante más de 1,5 s | STAT en STALE, LED apagado y duty cero |

Para el caso inválido desde el simulador, escribe temporalmente `POS,21.00` en el campo Trama y realiza un envío fragmentado. Restaura `POS,{mm}` al terminar. Para evidencia, descarga el CSV y registra en qué momento se observó el LED o adjunta una captura del instrumento. Las marcas TX/RX del CSV son del computador. El campo `ms` de STAT es de la placa. Completa los resultados observados luego de probar en hardware.

## Resultados observados con OLED

En la Nucleo se capturó `OLED,0x3C,READY` y la pantalla de tres líneas se confirmó visualmente. La siguiente traza muestra el funcionamiento de UART y el vencimiento de muestra con la OLED conectada:

```text
OLED,0x3C,READY
ACK,POS
STAT,2239,220,10000,STABLE,478,0
STAT,2439,240,11500,MOVING,542,0
STAT,3839,380,11500,STALE,0,0
```

El último `STAT` confirma el estado y la consigna PWM cero. `pos_um` conserva la última posición aceptada. La OLED muestra guiones para una posición vencida. Siguen pendientes la traza con la trama fragmentada y la medición física en A0.
