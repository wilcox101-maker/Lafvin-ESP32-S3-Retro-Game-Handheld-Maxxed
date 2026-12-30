// How long each button was held, and how much its contact bounced. MIT licence, see extras/LICENCE.txt.
#include "facts.h"

#define SETTLE_MS 10

button_time_t button_times[10];

void buttons_step(uint32_t held, uint32_t now_ms)
{
    static struct {bool raw, down; uint32_t changed, start, edges;} state[10];
    for (int i = 0; i < 10; i++)
    {
        const bool raw = held >> i & 1;
        if (raw != state[i].raw)
        {
            state[i].raw = raw;
            state[i].changed = now_ms;
            if (state[i].edges++ == 0 && !state[i].down)
                state[i].start = now_ms;
        }
        else if (state[i].edges && now_ms - state[i].changed >= SETTLE_MS)
        {
            // Quiet for long enough: this is what the button does now
            if (raw != state[i].down)
            {
                state[i].down = raw;
                button_times[i].bounces += state[i].edges - 1;
                if (raw)
                    button_times[i].presses++;
                else
                    button_times[i].held_ms = state[i].changed - state[i].start;
            }
            else
                button_times[i].bounces += state[i].edges;
            state[i].edges = 0;
        }
    }
}
