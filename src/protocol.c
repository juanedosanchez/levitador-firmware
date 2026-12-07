#include "protocol.h"
#include <string.h>

static bool digit(char value)
{
    return value >= '0' && value <= '9';
}

bool parse_position(const char *line, uint32_t *micrometres)
{
    if (strncmp(line, "POS,", 4) != 0) return false;
    line += 4;
    if (!digit(*line)) return false;
    uint32_t whole = 0;
    while (digit(*line)) {
        whole = whole * 10U + (uint32_t)(*line++ - '0');
        if (whole > 20U) return false;
    }
    uint32_t fraction = 0;
    if (*line == '.') {
        ++line;
        if (!digit(*line)) return false;
        for (uint32_t scale = 100U; scale && digit(*line); scale /= 10U) {
            fraction += scale * (uint32_t)(*line++ - '0');
        }
    }
    const uint32_t value = whole * 1000U + fraction;
    if (*line != '\0' || value < 1000U || value > 20000U) return false;
    *micrometres = value;
    return true;
}
