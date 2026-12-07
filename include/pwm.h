#pragma once
#include <stdbool.h>
#include <stdint.h>

bool pwm_init(void);
void pwm_set_permille(uint16_t duty);
