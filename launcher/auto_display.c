#include "auto_display.h"

#include "backends.h"

static unsigned seen_w, seen_h;   /* the screen's size as last looked at; 0x0 before the first look */

int oracles_auto_display_for(unsigned width, unsigned height)
{
    if (!width || !height) return 0;
    /* The shape in thousandths: 16:9 is 1778, give or take a line or two of an odd mode (1366x768, 1779); 21:9's
     * screens run from 2370 (2560x1080, 5120x2160) through 2389 (3440x1440) to 2400 (3840x1600).  16:10 (1600), 3:2
     * and 32:9 (3556) are neither. */
    const unsigned long shape = 1000ul * width / height;
    if (shape >= 1760ul && shape <= 1800ul) return ORACLES_AUTO_FULLSCREEN;
    if (shape >= 2300ul && shape <= 2450ul) return ORACLES_AUTO_ULTRAWIDE;
    return 0;
}

int oracles_auto_display_screen(struct SDL_Window *window, unsigned *width, unsigned *height)
{
    *width = *height = 0;
    if (!oracles_sdl_screen_size(window, width, height)) return 0;
    return oracles_auto_display_for(*width, *height);
}

int oracles_auto_display_poll(struct SDL_Window *window, int current, unsigned *width, unsigned *height)
{
    unsigned w = 0, h = 0;
    *width = *height = 0;
    if (!oracles_sdl_screen_size(window, &w, &h)) return 0;
    if (w == seen_w && h == seen_h) return 0;   /* the same screen as at the last look */
    seen_w = w; seen_h = h;
    const int want = oracles_auto_display_for(w, h);
    if (!want || want == current) return 0;
    *width = w; *height = h;
    return want;
}
