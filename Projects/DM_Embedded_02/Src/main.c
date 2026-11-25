#include "pins.h"
#include "timebase.h"

static unsigned lights_for(unsigned mode, unsigned beat)
{
    unsigned lane = beat % 4;
    switch (mode) {
    case 0: return 15u ^ (1u << lane);         /* one dark position */
    case 1: return (beat & 1u) ? 9u : 6u;     /* outside, inside */
    case 2: return (beat ^ (beat >> 1)) & 15; /* four-bit Gray code */
    default: return (1u << (lane + 1)) - 1u;  /* growing bar */
    }
}

int main(void)
{
    start_tick();
    leds_init();
    unsigned mode = 0;
    uint32_t window = now_ms();
    for (;;) {
        uint32_t elapsed = now_ms() - window;
        if (elapsed >= 3000) {
            window += 3000;
            mode = (mode + 1) % 4;
            continue;
        }
        leds(lights_for(mode, elapsed / 150));
        __WFI();
    }
}
