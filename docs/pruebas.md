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

El último `STAT` confirma el estado y la consigna PWM cero. `pos_um` conserva la última posición aceptada. La OLED muestra guiones para una posición vencida. La medición física en A0 sigue pendiente.

## Concurrencia y caducidad observadas

Extracto de las filas 1316–1331 de `traza-levitador.csv`. Se omiten los STAT repetidos entre MOVING y STALE. La primera columna está en milisegundos del computador.

```text
75885.7  TX parcial  "POS,"
75903.8  RX          STAT,502039,50200,10000,STALE,0,0
76102.9  RX          STAT,502239,50220,10000,STALE,0,0
76302.8  RX          STAT,502439,50240,10000,STALE,0,0
76502.8  RX          STAT,502639,50260,10000,STALE,0,0
76639.2  TX final    "11.50\n"
76641.9  RX          ACK,POS
76702.9  RX          STAT,502839,50280,11500,MOVING,542,0
78303.0  RX          STAT,504439,50440,11500,STALE,0,0
```

Los fragmentos quedaron separados por 753,5 ms según el reloj del computador. Hubo cuatro STAT. Entre el primero y el cuarto, el contador pasó de 50200 a 50260 y la posición registrada se mantuvo en 10,00 mm. La placa ya estaba en STALE al iniciar. Tras ACK,POS aplicó 11,50 mm y 54,2 %. Volvió a STALE con duty cero al quedar sin nuevas muestras. En otro tramo aparecen 10 respuestas `ERR,FRAME` seguidas de recuperación con `ACK,POS`. La traza no identifica la causa.

Si el computador no admite ambos dispositivos USB a la vez, conecta la Nucleo al equipo que ejecuta el simulador y el analizador lógico a un segundo equipo. Conecta el canal del analizador a A0 y su GND al GND de la Nucleo. Mantén abierto el envío de posiciones mientras capturas cada punto.
