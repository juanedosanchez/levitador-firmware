#pragma once

/* Startup-only diagnostic. Returns a complete UART status line. */
const char *oled_probe(void);

#include <stdint.h>

void oled_show(uint32_t position_um, const char *state, uint16_t duty_permille);
void oled_service(void);
