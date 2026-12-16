#ifndef ORACLES_MENU_PACING_H
#define ORACLES_MENU_PACING_H

#include <SDL3/SDL.h>

typedef struct {
    SDL_Texture *still;
    int direct;
    Uint64 next, period, refresh_at;
} OraclesMenuClock;

/* A VRR screen follows presentations, even when the current page has settled.
 * Keep the focused Windows menu presenting. Leave other platforms and
 * background windows on their existing event-driven path. */
static inline int oracles_menu_tick(OraclesMenuClock *clock, SDL_Window *window)
{
#ifdef _WIN32
    const SDL_WindowFlags flags = SDL_GetWindowFlags(window);
    if ((flags & SDL_WINDOW_INPUT_FOCUS) &&
        !(flags & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED))) {
        const Uint64 now = SDL_GetTicksNS();
        if (now >= clock->refresh_at || !clock->period) {
            const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
            const double hz = mode && mode->refresh_rate >= 24.0f ? mode->refresh_rate : 60.0;
            clock->period = (Uint64)(1.0e9 / hz + 0.5);
            clock->refresh_at = now + SDL_NS_PER_SECOND;
        }
        /* Charge drawing and any blocking VSync present to the same interval.
         * Keep fractional deadlines, but never replay frames after a stall. */
        if (clock->next > now) SDL_DelayPrecise(clock->next - now);
        else if (now - clock->next >= clock->period) clock->next = now;
        clock->next += clock->period;
        return 1;
    }
    clock->period = clock->next = 0;
#else
    (void)clock;
    (void)window;
#endif
    return 0;
}

/* Only cache a settled menu. Events may replace the renderer (including a
 * game launch), so release the texture before handing them to the UI. */
static inline void oracles_menu_clear(OraclesMenuClock *clock)
{
    if (clock->still) SDL_DestroyTexture(clock->still);
    clock->still = NULL;
}

/* Motion that only moves the pointer or a stick cannot replace the renderer.
 * The normal dirty flag still invalidates the picture when the selection or
 * input device changes. Triggers may be bound to menu actions. */
static inline void oracles_menu_event(OraclesMenuClock *clock, const SDL_Event *event)
{
    if (event->type == SDL_EVENT_MOUSE_MOTION || event->type == SDL_EVENT_JOYSTICK_AXIS_MOTION ||
        (event->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && event->gaxis.axis <= SDL_GAMEPAD_AXIS_RIGHTY)) return;
    oracles_menu_clear(clock);
}

static inline int oracles_menu_paint(OraclesMenuClock *clock, SDL_Renderer *renderer, int settled)
{
    int w, h;
    if (!settled || clock->direct || !SDL_GetRenderOutputSize(renderer, &w, &h) || w <= 0 || h <= 0) {
        oracles_menu_clear(clock);
        return 1;
    }
    if (clock->still && clock->still->w == w && clock->still->h == h &&
        SDL_RenderTexture(renderer, clock->still, NULL, NULL)) return 0;
    oracles_menu_clear(clock);
    clock->still = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h);
    if (!clock->still || !SDL_SetTextureBlendMode(clock->still, SDL_BLENDMODE_NONE) ||
        !SDL_SetRenderTarget(renderer, clock->still)) {
        oracles_menu_clear(clock);
        clock->direct = 1;
    }
    return 1;
}

static inline int oracles_menu_finish(OraclesMenuClock *clock, SDL_Renderer *renderer)
{
    if (!clock->still) return 1;
    if (SDL_SetRenderTarget(renderer, NULL) && SDL_RenderTexture(renderer, clock->still, NULL, NULL)) return 1;
    oracles_menu_clear(clock);
    clock->direct = 1;
    return 0;
}

#endif
