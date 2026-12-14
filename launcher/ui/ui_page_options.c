/* More options (ui_page_nav.h): the settings that had a line in settings.txt and no place in a menu, their names, their
 * values, their keys and pointer.  The layout is ui_page_cheats.c's, the page laid out as Cheats. */
#include "ui_page_nav.h"

#include <stdio.h>
#include <string.h>

typedef struct option_row {
    const char *label;
    const char *explanation;       /* 16:9's, beside the choices */
    const char *help, *help_note;  /* 4:3's, under the rows */
    unsigned count;                /* its values, ascending */
    const int *values;
    const char *const *names;
    const char *unit;              /* after a value that is none of them ("37 ms"), as settings.txt may hold */
} option_row;

static const int v_two[] = { 0, 1 };
static const int v_three[] = { 0, 1, 2 };
static const int v_four[] = { 0, 1, 2, 3 };
static const int v_camera[] = { 1, 2 };
static const int v_delay[] = { 20, 30, 40, 50, 60, 70 };
static const int v_dark[] = { 0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50 };
static const char *const n_off_on[] = { "Off", "On" };
static const char *const n_aspect[] = { "Auto", "16:9", "4:3" };
static const char *const n_camera[] = { "1", "2" };
static const char *const n_delay[] = { "20 ms", "30 ms", "40 ms", "50 ms", "60 ms", "70 ms" };
static const char *const n_resampler[] = { "Box", "Sinc" };
static const char *const n_colour[] = { "Launcher", "Accurate", "Fast" };
static const char *const n_frontlight[] = { "Central", "Above", "Below" };
static const char *const n_dark[] = { "Off", "5%", "10%", "15%", "20%", "25%", "30%", "35%", "40%", "45%", "50%" };
static const char *const n_blend[] = { "Off", "Mix", "Ghosting", "Fast ghosting" };
static const char *const n_hardware[] = { "GBC", "GBA" };

#define GAMBATTE_NOTE "Used by the Gambatte core (Display \xe2\x80\xba Core)."
#define NEXT_GAME "Used by the next game started."
#define LIVE_HUD "Applies when you resume play."

static const option_row rows[ORACLES_OPTIONS] = {
    [ORACLES_OPTION_SKIP_LAUNCHER] = { "Skip the launcher",
        "On: the launcher opened starts its game at once. Quit to launcher, in the game's pause, brings this menu back.",
        "On: the launcher opened starts its game at once.", "Quit to launcher, in the game's pause, brings this menu back.", 2, v_two, n_off_on, "" },
    [ORACLES_OPTION_LOAD_STATE] = { "Load state at launch",
        "On: the game the launcher starts by itself loads its savestate at once, as F7 does.",
        "On: the game started by itself loads its savestate.", "Only with Skip the launcher.", 2, v_two, n_off_on, "" },
    [ORACLES_OPTION_PAUSE_UNFOCUSED] = { "Pause without menu",
        "Command-line games without a pause menu wait silently while unfocused.",
        "For command-line games without a pause menu.", NEXT_GAME, 2, v_two, n_off_on, "" },
    [ORACLES_OPTION_REWIND] = { "Rewind",
        "On: the game keeps its last half hour, and F9 (or B with LB, below) goes back through it.",
        "On: F9 goes back through the last half hour.", NEXT_GAME, 2, v_two, n_off_on, "" },
    [ORACLES_OPTION_B_COMBOS] = { "B button combos",
        "On: on a controller, B held, then LB rewinds, RB fast-forwards, R3 changes the view, L3 opens the menu.",
        "On: B held with LB, RB, R3 or L3 is a shortcut.", NEXT_GAME, 2, v_two, n_off_on, "" },
    [ORACLES_OPTION_ASPECT] = { "View shape",
        "The Enhanced view's shape: the screen's (Auto), or the one named. From the next launch.",
        "The view's shape: the screen's (Auto), or the one named.", "From the next launch.", 3, v_three, n_aspect, "" },
    [ORACLES_OPTION_CAMERA] = { "Camera profile",
        "The Enhanced camera: 2 follows Link at his own speed and settles when he stops; 1 is the earlier one.",
        "2 follows Link at his own speed; 1 is the earlier one.", NEXT_GAME, 2, v_camera, n_camera, "" },
    [ORACLES_OPTION_GRAPHICS_PATCH] = { "New Link sprite",
        "On: Link is drawn with the new sprite (the graphics patch beside the launcher). Off: the game's own Link.",
        "On: the new Link sprite. Off: the game's own Link.", NEXT_GAME, 2, v_two, n_off_on, "" },
    [ORACLES_OPTION_LINK_PHASE] = { "Link in phase",
        "A trial: Link drawn in phase on a diagonal walk. Nothing with the Smooth camera.",
        "A trial: Link drawn in phase on a diagonal walk.", "Nothing with the Smooth camera.", 2, v_two, n_off_on, "" },
    [ORACLES_OPTION_SOUND_DELAY] = { "Sound delay",
        "How late the sound is heard. Lower answers sooner; too low, and gaps are heard.",
        "How late the sound is heard. Lower answers sooner.", "Too low, and gaps are heard on a busy computer.", 6, v_delay, n_delay, " ms" },
    [ORACLES_OPTION_GAMBATTE] = { "Gambatte",
        "Configure sound, video, hardware and input for the Gambatte core.",
        "Open the seven Gambatte core settings.", "Select the core under Display.", 0, NULL, NULL, "" },
    [ORACLES_OPTION_GAMBATTE_RESAMPLER] = { "Sound resampler",
        "Gambatte core. Sinc: RetroArch's, the cleanest. Box: the launcher's own.",
        "Sinc: RetroArch's, the cleanest. Box: the launcher's own.", GAMBATTE_NOTE, 2, v_two, n_resampler, "" },
    [ORACLES_OPTION_GAMBATTE_COLOUR] = { "Corrected colours",
        "Gambatte core, colour correction on: the launcher's colours, or RetroArch's.",
        "With colour correction on: whose colours.", GAMBATTE_NOTE, 3, v_three, n_colour, "" },
    [ORACLES_OPTION_GAMBATTE_FRONTLIGHT] = { "Frontlight",
        "Gambatte core, with Accurate colours: where the screen's light comes from.",
        "With Accurate colours: where the light comes from.", GAMBATTE_NOTE, 3, v_three, n_frontlight, "" },
    [ORACLES_OPTION_GAMBATTE_DARK_FILTER] = { "Dark filter",
        "Gambatte core: the colours darkened, the lighter ones more, as RetroArch's Dark Filter Level.",
        "The colours darkened, the lighter ones more.", GAMBATTE_NOTE, 11, v_dark, n_dark, "%" },
    [ORACLES_OPTION_GAMBATTE_BLEND] = { "Frame blending",
        "Gambatte core: each frame mixed with those before it, as on an LCD.",
        "Each frame mixed with those before it.", GAMBATTE_NOTE, 4, v_four, n_blend, "" },
    [ORACLES_OPTION_GAMBATTE_HARDWARE] = { "Console",
        "Gambatte core: the console the game runs on, a Game Boy Color or Advance, from its next power on.",
        "A Game Boy Color or a Game Boy Advance.", GAMBATTE_NOTE, 2, v_two, n_hardware, "" },
    [ORACLES_OPTION_GAMBATTE_OPPOSING] = { "Opposing directions",
        "Gambatte core. On: up with down, and left with right, reach the game together.",
        "On: up with down, and left with right, reach the game.", GAMBATTE_NOTE, 2, v_two, n_off_on, "" },
    [ORACLES_OPTION_FOCUS_RESUME] = { "Auto-resume",
        "With Pause when unfocused on, pause silently and resume when focus returns.",
        "With Pause when unfocused on, pause silently and resume when focus returns.", NEXT_GAME, 2, v_two, n_off_on, "" },
    [ORACLES_OPTION_HUD_HEARTS] = { "Large hearts",
        "Keep hearts at game size on half-scale Floating panels.",
        "Keep hearts at game size on half-scale Floating panels.", LIVE_HUD, 2, v_two, n_off_on, "" },
    [ORACLES_OPTION_HUD_SWAP] = { "Item/Rupees Swap",
        "Put items at top right and rupees at bottom left in the Floating HUD.",
        "Put items at top right and rupees at bottom left in the Floating HUD.", LIVE_HUD, 2, v_two, n_off_on, "" },
    [ORACLES_OPTION_HUD_GRID] = { "Compact grid",
        "Tighten Floating hotkey spacing and show ten cells on a controller.",
        "Tighten Floating hotkey spacing and show ten cells on a controller.", LIVE_HUD, 2, v_two, n_off_on, "" },
    [ORACLES_OPTION_HUD_INSET] = { "Inset panels",
        "Keep Near Floating panels inside the central 240 pixels in 16:9.",
        "Keep Near Floating panels inside the central 240 pixels in 16:9.", LIVE_HUD, 2, v_two, n_off_on, "" },
};

const char oracles_options_change[] = "Change";

const char *oracles_options_label(unsigned option) { return option < ORACLES_OPTIONS ? rows[option].label : ""; }
const char *oracles_options_explanation(unsigned option) { return option < ORACLES_OPTIONS ? rows[option].explanation : ""; }
const char *oracles_options_help(unsigned option) { return option < ORACLES_OPTIONS ? rows[option].help : ""; }
const char *oracles_options_help_note(unsigned option) { return option < ORACLES_OPTIONS ? rows[option].help_note : ""; }
int oracles_options_two(unsigned option) { return option < ORACLES_OPTIONS && rows[option].count == 2u; }

OraclesOptionsRange oracles_options_range(const OraclesHomeNav *nav, OraclesUiLayout layout)
{
    const unsigned row = nav->row < ORACLES_OPTIONS ? nav->row : 0u;
    const unsigned begin = row >= ORACLES_OPTIONS_MAIN ? ORACLES_OPTIONS_MAIN : 0u;
    const unsigned end = begin ? ORACLES_OPTIONS : ORACLES_OPTIONS_MAIN;
    const unsigned capacity = oracles_options_visible(layout);
    const unsigned shown = capacity < end - begin ? capacity : end - begin;
    unsigned top = nav->options_first;
    if (top < begin) top = begin;
    if (top > end - shown) top = end - shown;
    if (row < top) top = row;
    if (row >= top + shown) top = row + 1u - shown;
    return (OraclesOptionsRange){ begin, end, top, shown };
}

unsigned oracles_options_top(const OraclesHomeNav *nav) { return oracles_options_range(nav, nav->layout).top; }

/* The index of the option's value among its values, -1 for one that is none of them. */
static int value_index(const OraclesHomeNav *nav, unsigned option)
{
    const option_row *o = &rows[option];
    for (unsigned i = 0; i < o->count; i++) if (o->values[i] == nav->more[option]) return (int)i;
    return -1;
}

static void value_name(const OraclesHomeNav *nav, unsigned option, char *out, size_t capacity)
{
    const int i = value_index(nav, option);
    if (i >= 0) snprintf(out, capacity, "%s", rows[option].names[i]);
    else snprintf(out, capacity, "%d%s", nav->more[option], rows[option].unit);
}

int oracles_options_cells(const OraclesHomeNav *nav, unsigned option, char cells[2][ORACLES_OPTION_NAME])
{
    cells[0][0] = cells[1][0] = 0;
    if (option >= ORACLES_OPTIONS || option == ORACLES_OPTION_GAMBATTE) return -1;
    if (oracles_options_two(option)) {
        for (int c = 0; c < 2; c++) snprintf(cells[c], ORACLES_OPTION_NAME, "%s", rows[option].names[c]);
        return value_index(nav, option);
    }
    value_name(nav, option, cells[0], ORACLES_OPTION_NAME);
    snprintf(cells[1], ORACLES_OPTION_NAME, "%s", oracles_options_change);
    return 0;
}

const char *const *oracles_options_names(unsigned option, unsigned *count)
{
    *count = option < ORACLES_OPTIONS ? rows[option].count : 0u;
    return option < ORACLES_OPTIONS ? rows[option].names : NULL;
}

static OraclesHomeCommand set_value(OraclesHomeNav *nav, unsigned option, int value)
{
    if (nav->more[option] == value) return ORACLES_HOME_STAY;
    nav->more[option] = value;
    /* The two the home screen reads when the launcher opens. */
    if (option == ORACLES_OPTION_SKIP_LAUNCHER) nav->skip_launcher = value;
    if (option == ORACLES_OPTION_LOAD_STATE) nav->load_state_at_launch = value;
    return ORACLES_HOME_STORE;
}

/* The value after (`step` 1) or before (-1) the option's, around: the next of its values greater, or the last one
 * lesser, so that a value settings.txt holds between two of them steps onto its neighbour. */
static OraclesHomeCommand step_value(OraclesHomeNav *nav, unsigned option, int step)
{
    const option_row *o = &rows[option];
    const int value = nav->more[option];
    if (step > 0) {
        for (unsigned i = 0; i < o->count; i++) if (o->values[i] > value) return set_value(nav, option, o->values[i]);
        return set_value(nav, option, o->values[0]);
    }
    for (unsigned i = o->count; i-- > 0;) if (o->values[i] < value) return set_value(nav, option, o->values[i]);
    return set_value(nav, option, o->values[o->count - 1u]);
}

int oracles_options_scroll(OraclesHomeNav *nav, int direction)
{
    const OraclesOptionsRange list = oracles_options_range(nav, nav->layout);
    if (!direction || (direction < 0 ? list.top == list.begin : list.top + list.shown == list.end)) return 0;
    nav->options_first = direction < 0 ? list.top - 1u : list.top + 1u;
    nav->row = nav->options_first + (nav->row - list.top);
    return 1;
}

void oracles_options_open(OraclesHomeNav *nav)
{
    nav->screen = ORACLES_SCREEN_OPTIONS;
    nav->row = nav->in_game ? ORACLES_OPTION_HUD_HEARTS : 0u;
    nav->options_first = nav->in_game ? ORACLES_OPTIONS_MAIN - oracles_options_visible(nav->layout) : 0u;
}

/* Leave three rows ahead of the selection when moving down, so the whole
 * HUD group comes into view without a jump at the first switch. */
static void move_option(OraclesHomeNav *nav, unsigned row, int down)
{
    const OraclesOptionsRange list = oracles_options_range(nav, nav->layout);
    nav->options_first = list.top;
    if (!list.begin) {
        if (row >= ORACLES_OPTION_HUD_HEARTS) nav->options_first = list.end - list.shown;
        else if (down && row + (list.end - ORACLES_OPTION_HUD_HEARTS) > list.top + list.shown && list.top + list.shown < list.end)
            ++nav->options_first;
    }
    nav->row = row;
    nav->options_first = oracles_options_top(nav);
}

OraclesHomeCommand oracles_options_act(OraclesHomeNav *nav, OraclesHomeAction action)
{
    if (nav->row >= ORACLES_OPTIONS) nav->row = 0;
    const unsigned row = nav->row;
    const OraclesOptionsRange list = oracles_options_range(nav, nav->layout);
    switch (action) {
        case ORACLES_HOME_UP: move_option(nav, row == list.begin ? list.end - 1u : row - 1u, 0); return ORACLES_HOME_STAY;
        case ORACLES_HOME_DOWN: move_option(nav, row + 1u == list.end ? list.begin : row + 1u, 1); return ORACLES_HOME_STAY;
        case ORACLES_HOME_LEFT: return row == ORACLES_OPTION_GAMBATTE ? ORACLES_HOME_STAY : step_value(nav, row, -1);
        case ORACLES_HOME_RIGHT:
        case ORACLES_HOME_OK:
            if (row != ORACLES_OPTION_GAMBATTE) return step_value(nav, row, 1);
            nav->options_parent_first = list.top;
            nav->row = nav->options_first = ORACLES_OPTION_GAMBATTE_RESAMPLER;
            return ORACLES_HOME_STAY;
        case ORACLES_HOME_BACK:
            if (list.begin) {
                nav->row = ORACLES_OPTION_GAMBATTE;
                nav->options_first = nav->options_parent_first;
                return ORACLES_HOME_STAY;
            }
            /* Back to the pause's menu, or to Settings, on More options. */
            if (nav->in_game) {
                nav->screen = ORACLES_SCREEN_PAUSE;
                oracles_home_focus_item(nav, ORACLES_HOME_ITEM_MORE);
                return ORACLES_HOME_STAY;
            }
            nav->screen = ORACLES_SCREEN_ABOUT;
            nav->row = oracles_about_rows(nav) - 2u;
            return ORACLES_HOME_STAY;
    }
    return ORACLES_HOME_STAY;
}

OraclesHomeCommand oracles_options_click(OraclesHomeNav *nav, unsigned row, int option)
{
    if (row >= ORACLES_OPTIONS) return ORACLES_HOME_STAY;
    nav->row = row;
    nav->options_first = oracles_options_top(nav);
    if (row == ORACLES_OPTION_GAMBATTE) return oracles_options_act(nav, ORACLES_HOME_OK);
    if (option < 0 || option > 1) return ORACLES_HOME_STAY;
    if (oracles_options_two(row)) return set_value(nav, row, rows[row].values[option]);
    return option == 1 ? step_value(nav, row, 1) : ORACLES_HOME_STAY;   /* Change; the value itself is no button */
}
