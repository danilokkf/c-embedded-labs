#include "pins.h"
#include "timebase.h"

int main(void)
{
    /* Two lights travel in opposite directions. The slower light advances
       every third beat; at a crossing a single LED is lit. */
    unsigned clockwise = 0;
    unsigned counterclockwise = 3;
    unsigned slow_beats = 0;
    leds_init();
    start_tick();
    for (;;) {
        leds((1u << clockwise) | (1u << counterclockwise));
        delay_ms(180);
        clockwise = (clockwise + 1) % 4;
        if (++slow_beats == 3) {
            counterclockwise = (counterclockwise + 3) % 4;
            slow_beats = 0;
        }
    }
}
