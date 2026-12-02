/* Window chosen for the screen: a 16:9 desktop (1920x1080, 2560x1440, 3840x2160) asks for Fullscreen, a 21:9 one
 * (2560x1080, 3440x1440, 3840x1600, 5120x2160) for UltraWide; any other shape for nothing.
 *
 * Two moments look at it.  While the launcher or a game runs, the screen counts each time its size is first seen or
 * changes: Window then goes to its choice, unless it is on it already (oracles_auto_display_poll).  Between two
 * changes of the screen Window is the player's: a choice made by hand holds until the screen changes again.  And right
 * after a savestate is loaded in a game, every time (oracles_auto_display_screen; session.c).
 * The home screen takes the choice at once; a game goes on from the frame it was at on the other surface. */
#ifndef ORACLES_AUTO_DISPLAY_H
#define ORACLES_AUTO_DISPLAY_H

struct SDL_Window;

/* Display's Window values (ui_home_nav.h). */
#define ORACLES_AUTO_FULLSCREEN 3
#define ORACLES_AUTO_ULTRAWIDE 4

/* The pure rule: the Window a screen of width x height asks for, 0 for none. */
int oracles_auto_display_for(unsigned width, unsigned height);
/* The Window the screen of `window` asks for now, its size in *width x *height; 0 for none or a screen not known. */
int oracles_auto_display_screen(struct SDL_Window *window, unsigned *width, unsigned *height);
/* Looks at the screen of `window`: the Window to change to (ORACLES_AUTO_FULLSCREEN or ORACLES_AUTO_ULTRAWIDE) when its
 * size is new, asks for one and `current` (Display's Window, any other value for a window) is not it already, the size
 * in *width x *height; else 0. */
int oracles_auto_display_poll(struct SDL_Window *window, int current, unsigned *width, unsigned *height);

#endif
