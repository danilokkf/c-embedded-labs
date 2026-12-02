#include "serial.h"

static unsigned update(unsigned state, char command)
{
    static const char colors[] = "gorb"; /* green, orange, red, blue */
    if (command == '+') return 15;
    if (command == '-') return 0;
    for (unsigned i = 0; i < 4; ++i) {
        if (command == colors[i]) return state | (1u << i);
        if (command == colors[i] - ('a' - 'A')) return state & ~(1u << i);
    }
    return state;
}

int main(void)
{
    const char hex[] = "0123456789ABCDEF";
    unsigned state = 0;
    leds_init();
    leds(state);
    serial_start();
    for (;;) {
        uint32_t status = USART3->SR;
        if (!(status & (USART_SR_RXNE | USART_SR_ORE))) continue;
        char command = (char)USART3->DR;
        if (status & (USART_SR_FE | USART_SR_NE | USART_SR_ORE)) {
            send_char('!');
            continue;
        }
        if (command == '\r' || command == '\n') continue;
        state = update(state, command);
        leds(state);
        send_char(hex[state]);
    }
}
