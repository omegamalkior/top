#include "cursor_idle.h"

#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_touch.h>

static int hidden;
static Uint64 moved_ms;   /* when the mouse last did something; 0 before the first loop */

void oracles_cursor_idle_event(const SDL_Event *e)
{
    switch (e->type) {
        case SDL_EVENT_MOUSE_MOTION:
            if (e->motion.which == SDL_TOUCH_MOUSEID) return;   /* a finger is no mouse */
            /* A motion without a move (the window shown, raised or resized under a still mouse) wakes nothing. */
            if (e->motion.xrel == 0.0f && e->motion.yrel == 0.0f) return;
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (e->button.which == SDL_TOUCH_MOUSEID) return;
            break;
        case SDL_EVENT_MOUSE_WHEEL:
            if (e->wheel.which == SDL_TOUCH_MOUSEID) return;
            break;
        default: return;
    }
    moved_ms = SDL_GetTicks();
    if (hidden) { SDL_ShowCursor(); hidden = 0; }
}

void oracles_cursor_idle_tick(void)
{
    const Uint64 now = SDL_GetTicks();
    if (!moved_ms) moved_ms = now ? now : 1;   /* the still time counts from the first loop */
    if (!hidden && (double)(now - moved_ms) >= ORACLES_CURSOR_IDLE_MS) { SDL_HideCursor(); hidden = 1; }
}

int oracles_cursor_idle_wait_ms(void)
{
    if (hidden) return -1;
    const Uint64 now = SDL_GetTicks();
    if (!moved_ms) return 0;
    const double left = ORACLES_CURSOR_IDLE_MS - (double)(now - moved_ms);
    return left > 0.0 ? (int)left + 1 : 0;
}
