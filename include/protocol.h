#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Accept POS, followed by unsigned millimetres with up to 3 decimal places. */
bool parse_position(const char *line, uint32_t *micrometres);
