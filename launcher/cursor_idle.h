/* The mouse pointer hidden once the mouse has been still for a while, over the home screen, the pause and the game
 * alike, and shown again the moment it moves, clicks or scrolls.  One state for the process: the home screen lends its
 * window to the game, and the pointer is the window's. */
#ifndef ORACLES_CURSOR_IDLE_H
#define ORACLES_CURSOR_IDLE_H

#include <SDL3/SDL_events.h>

/* How long the mouse stays still before its pointer goes. */
#define ORACLES_CURSOR_IDLE_MS 2500.0

/* An event of the loop that has the window: the mouse's show the pointer again. */
void oracles_cursor_idle_event(const SDL_Event *e);
/* Once per turn of that loop: hides the pointer when the mouse has been still long enough. */
void oracles_cursor_idle_tick(void);
/* The milliseconds until the pointer is due to go, for a loop that waits for events; -1 once it is hidden. */
int oracles_cursor_idle_wait_ms(void);

#endif
