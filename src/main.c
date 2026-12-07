#include "board.h"
#include "oled.h"
#include "protocol.h"
#include "pwm.h"
#include "uart.h"
#include <stdio.h>

enum { UPDATE_MS = 10, REPORT_MS = 200, STALE_MS = 1500, SETTLE_MS = 500 };
static uint32_t position, last_sample, updates, dropped;
static bool has_sample, stable, settling;
static uint32_t settle_started;
static uint16_t duty;
static const char *state = "WAIT";

static void send(const char *line)
{
    if (!uart_send(line)) ++dropped;
}

static void receive(uint32_t now)
{
    static char line[32];
    static size_t length;
    static bool discard;
    char byte;
    switch (uart_read(&byte)) {
    case UART_EMPTY: return;
    case UART_ERROR: discard = true; return;
    case UART_BYTE: break;
    }
    if (byte == '\r' || byte == '\n') {
        if (discard) send("ERR,FRAME\r\n");
        else if (length) {
            line[length] = '\0';
            uint32_t sample;
            if (parse_position(line, &sample)) {
                position = sample;
                last_sample = now;
                has_sample = true;
                send("ACK,POS\r\n");
            } else send("ERR,POS\r\n");
        }
        discard = false;
        length = 0;
    } else if (!discard) {
        if (byte < 32 || byte > 126 || length == sizeof(line) - 1U) discard = true;
        else line[length++] = byte;
    }
}

static void update(uint32_t now)
{
    ++updates;
    if (!has_sample || now - last_sample >= STALE_MS) {
        state = has_sample ? "STALE" : "WAIT";
        stable = settling = false;
        duty = 0;
        led_set(0);
    } else {
        const uint32_t error = position >= 10000U ? position - 10000U : 10000U - position;
        if (error > 500U) stable = false;
        if (error <= 300U) {
            if (!settling) settle_started = now;
            settling = true;
            if (now - settle_started >= SETTLE_MS) stable = true;
        } else settling = false;
        state = stable ? "STABLE" : "MOVING";
        led_set(stable || ((now / 250U) % 2U == 0U));
        /* Indicación de banco, lineal de 10 a 90 % en el rango del protocolo. */
        duty = (uint16_t)(100U + (position - 1000U) * 800U / 19000U);
    }
    pwm_set_permille(duty);
}

int main(void)
{
    HAL_Init();
    if (board_clock_init() != HAL_OK) for (;;) {}
    led_init();
    if (!uart_init()) for (;;) {}
    if (!pwm_init()) {
        send("ERR,PWM_INIT\r\n");
        for (;;) uart_service_tx();
    }

    send("BOOT,LEVITADOR\r\n");
    send(oled_probe());
    uint32_t last_update = HAL_GetTick(), last_report = last_update;
    for (;;) {
        const uint32_t now = HAL_GetTick();
        receive(now);
        uart_service_tx();
        oled_service();
        if (now - last_update >= UPDATE_MS) {
            last_update = now;
            update(now);
        }
        if (now - last_report >= REPORT_MS) {
            last_report = now;
            char message[112];
            snprintf(message, sizeof message, "STAT,%lu,%lu,%lu,%s,%u,%lu\r\n",
                     (unsigned long)now, (unsigned long)updates, (unsigned long)position,
                     state, (unsigned)duty, (unsigned long)dropped);
            send(message);
            oled_show(position, state, duty);
        }
    }
}
