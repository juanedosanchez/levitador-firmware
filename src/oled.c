#include "board.h"
#include "oled.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

static I2C_HandleTypeDef bus;
static uint16_t display_address;

static HAL_StatusTypeDef transfer(uint16_t address, uint8_t *bytes, uint16_t size)
{
    return HAL_I2C_Master_Transmit(&bus, address, bytes, size, 30U);
}

const char *oled_probe(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();
    GPIO_InitTypeDef pins = {
        .Pin = GPIO_PIN_8 | GPIO_PIN_9, .Mode = GPIO_MODE_AF_OD,
        .Pull = GPIO_PULLUP, .Speed = GPIO_SPEED_FREQ_LOW,
        .Alternate = GPIO_AF4_I2C1
    };
    HAL_GPIO_Init(GPIOB, &pins);
    bus.Instance = I2C1;
    /* PCLK1 at 16 MHz. Conservative standard-mode timing. */
    bus.Init.Timing = 0x00300F24U;
    bus.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    if (HAL_I2C_Init(&bus) != HAL_OK) return "OLED,I2C_INIT_ERROR\r\n";

    uint16_t address = 0x3CU << 1;
    if (HAL_I2C_IsDeviceReady(&bus, address, 1U, 15U) != HAL_OK) {
        address = 0x3DU << 1;
        if (HAL_I2C_IsDeviceReady(&bus, address, 1U, 15U) != HAL_OK)
            return "OLED,NOT_FOUND\r\n";
    }

    /* SSD1306-compatible 128x64 initialization. */
    uint8_t init[] = {
        0x00, 0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
        0x8D, 0x14, 0x20, 0x02, 0xA1, 0xC8, 0xDA, 0x12,
        0x81, 0x7F, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6
    };
    if (transfer(address, init, sizeof init) != HAL_OK) goto failed;
    for (unsigned page = 0; page < 8U; ++page) {
        uint8_t command[] = {0x00, (uint8_t)(0xB0U + page), 0x00, 0x10};
        uint8_t data[129] = {0x40};
        if (transfer(address, command, sizeof command) != HAL_OK ||
            transfer(address, data, sizeof data) != HAL_OK) goto failed;
    }
    uint8_t on[] = {0x00, 0xAF};
    if (transfer(address, on, sizeof on) != HAL_OK) goto failed;
    display_address = address;
    HAL_NVIC_EnableIRQ(I2C1_EV_IRQn);
    HAL_NVIC_EnableIRQ(I2C1_ER_IRQn);
    return address == 0x78U ? "OLED,0x3C,READY\r\n" :
                             "OLED,0x3D,READY\r\n";

failed:
    return address == 0x78U ? "OLED,0x3C,WRITE_ERROR\r\n" :
                             "OLED,0x3D,WRITE_ERROR\r\n";
}

/* Five columns per glyph, least significant bit at the top. */
static const uint8_t glyphs[128][5] = {
    ['0']={62,81,73,69,62}, ['1']={0,66,127,64,0}, ['2']={66,97,81,73,70},
    ['3']={33,65,69,75,49}, ['4']={24,20,18,127,16}, ['5']={39,69,69,69,57},
    ['6']={60,74,73,73,48}, ['7']={1,113,9,5,3}, ['8']={54,73,73,73,54},
    ['9']={6,73,73,41,30}, ['.']={0,96,96,0,0}, ['%']={35,19,8,100,98},
    ['-']={8,8,8,8,8}, ['A']={126,17,17,17,126}, ['B']={127,73,73,73,54},
    ['D']={127,65,65,34,28}, ['E']={127,73,73,73,65}, ['G']={62,65,73,73,122},
    ['I']={0,65,127,65,0}, ['L']={127,64,64,64,64}, ['M']={127,2,12,2,127},
    ['N']={127,4,8,16,127}, ['O']={62,65,65,65,62}, ['P']={127,9,9,9,6},
    ['S']={70,73,73,73,49}, ['T']={1,1,127,1,1}, ['U']={63,64,64,64,63},
    ['V']={31,32,64,32,31}, ['W']={63,64,56,64,63}, ['m']={124,4,24,4,120},
};
enum { ROW_COUNT = 3, ROW_BYTES = 97 };
static uint8_t rows[ROW_COUNT][ROW_BYTES];
static uint8_t command[4];
static unsigned row;
static enum { IDLE, SEND_COMMAND, SEND_ROW, ROW_IN_FLIGHT } phase;

static void render_row(uint8_t *destination, const char *text)
{
    memset(destination, 0, ROW_BYTES);
    destination[0] = 0x40;
    for (unsigned i = 0; text[i] && i < (ROW_BYTES - 1U) / 6U; ++i)
        memcpy(destination + 1U + i * 6U, glyphs[(uint8_t)text[i] & 0x7FU], 5);
}

void oled_show(uint32_t position_um, const char *state, uint16_t duty_permille)
{
    if (!display_address || phase != IDLE) return;
    char text[24];
    if (!strcmp(state, "WAIT") || !strcmp(state, "STALE")) {
        render_row(rows[0], "POS  -- mm");
    } else {
        snprintf(text, sizeof text, "POS  %lu.%02lu mm",
                 (unsigned long)(position_um / 1000U),
                 (unsigned long)((position_um % 1000U) / 10U));
        render_row(rows[0], text);
    }
    snprintf(text, sizeof text, "EST  %s", state);
    render_row(rows[1], text);
    snprintf(text, sizeof text, "PWM  %u.%u %%", duty_permille / 10U, duty_permille % 10U);
    render_row(rows[2], text);
    row = 0;
    phase = SEND_COMMAND;
}

void oled_service(void)
{
    if (phase == IDLE || HAL_I2C_GetState(&bus) != HAL_I2C_STATE_READY) return;
    if (phase != SEND_COMMAND && HAL_I2C_GetError(&bus) != HAL_I2C_ERROR_NONE) {
        phase = IDLE;
        return;
    }
    if (phase == ROW_IN_FLIGHT) {
        phase = ++row == ROW_COUNT ? IDLE : SEND_COMMAND;
        return;
    }
    if (phase == SEND_COMMAND) {
        command[0] = 0x00;
        command[1] = (uint8_t)(0xB1U + row * 2U);
        command[2] = 0x04;
        command[3] = 0x11;
        phase = HAL_I2C_Master_Transmit_IT(&bus, display_address, command, sizeof command) == HAL_OK
                ? SEND_ROW : IDLE;
    } else {
        phase = HAL_I2C_Master_Transmit_IT(&bus, display_address, rows[row], ROW_BYTES) == HAL_OK
                ? ROW_IN_FLIGHT : IDLE;
    }
}

void I2C1_EV_IRQHandler(void) { HAL_I2C_EV_IRQHandler(&bus); }
void I2C1_ER_IRQHandler(void) { HAL_I2C_ER_IRQHandler(&bus); }
