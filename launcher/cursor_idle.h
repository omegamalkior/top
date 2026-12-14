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


#include <stdint.h>

#define ORACLES_CURSOR_IDLE_NS UINT64_C(2000000000)

typedef struct OraclesCursorIdle {
    uint64_t since_ns;   /* the mouse's last move, button or wheel, or the game's start or resume */
    int armed;           /* the cursor hides in play: from the start on a desktop; where a finger points, from a mouse's first move,
                          * button or wheel */
    int hidden;
} OraclesCursorIdle;

/* The game starts or resumes at `now_ns`: the wait counts from there.  1 when the cursor is to be shown again. */
static inline int oracles_cursor_idle_play(OraclesCursorIdle *c, uint64_t now_ns)
{
    const int was = c->hidden;
    c->since_ns = now_ns;
    c->hidden = 0;
    return was;
}

/* The mouse moved, or a button of it or its wheel, in play, seen at `now_ns`.  1 when the cursor is to be shown again. */
static inline int oracles_cursor_idle_moved(OraclesCursorIdle *c, uint64_t now_ns)
{
    c->armed = 1;
    return oracles_cursor_idle_play(c, now_ns);
}

/* A pen's move or touch at `now_ns`, which SDL gives as a mouse's: the cursor shown again as a mouse shows it where it
 * hides, but a pen does not make it hide where a finger points (Android's pen keeps its own pointer).  1 when the cursor
 * is to be shown again. */
static inline int oracles_cursor_idle_pen(OraclesCursorIdle *c, uint64_t now_ns)
{
    return c->armed ? oracles_cursor_idle_moved(c, now_ns) : 0;
}

/* The pause menu or the home screen, which the mouse clicks: shown, and no wait until the game resumes.  1 when the
 * cursor is to be shown again. */
static inline int oracles_cursor_idle_shown(OraclesCursorIdle *c)
{
    const int was = c->hidden;
    c->hidden = 0;
    return was;
}

/* Whether the wait runs, which only then asks the time (oracles_cursor_idle_due). */
static inline int oracles_cursor_idle_counting(const OraclesCursorIdle *c) { return c->armed && !c->hidden; }

/* In play at `now_ns`: 1 when the cursor is to be hidden now, the mouse still since ORACLES_CURSOR_IDLE_NS. */
static inline int oracles_cursor_idle_due(OraclesCursorIdle *c, uint64_t now_ns)
{
    if (!oracles_cursor_idle_counting(c) || now_ns < c->since_ns || now_ns - c->since_ns < ORACLES_CURSOR_IDLE_NS) return 0;
    c->hidden = 1;
    return 1;
}

#endif
