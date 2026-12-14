/* The SDL 3 backend's input (backends.h): the keyboard's and the controller's bindings, the item hotkeys, the menu's
 * button or trigger, the touch screen, and the events handed to the host. */
#include "sdl_backend_internal.h"
#include "cursor_idle.h"

/* Android's Back is Escape there (SDLK_AC_BACK); elsewhere, a media keyboard's Back is a key like any other. */
#ifdef __ANDROID__
#define ANDROID_BACK(key) ((key) == SDLK_AC_BACK)
#else
#define ANDROID_BACK(key) 0
#endif

static int translate_key(const sdl_backend *backend, SDL_Keycode key, unsigned *button)
{
    for (unsigned i = 0; i < ORACLES_BINDINGS; i++) {
        if (backend->keys[i] != SDLK_UNKNOWN && backend->keys[i] == key) { *button = 1u << i; return 1; }
    }
    return 0;
}

static int translate_controller_button(const sdl_backend *backend, SDL_GamepadButton button, unsigned *out)
{
    static const unsigned pad_buttons[4] = { ORACLES_KEY_A, ORACLES_KEY_B, ORACLES_KEY_SELECT, ORACLES_KEY_START };
    switch (button) {
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: *out = ORACLES_KEY_RIGHT; return 1;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: *out = ORACLES_KEY_LEFT; return 1;
        case SDL_GAMEPAD_BUTTON_DPAD_UP: *out = ORACLES_KEY_UP; return 1;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: *out = ORACLES_KEY_DOWN; return 1;
        default: break;
    }
    for (unsigned i = 0; i < 4; i++) {
        if (backend->pad[i] != SDL_GAMEPAD_BUTTON_INVALID && backend->pad[i] == button) { *out = pad_buttons[i]; return 1; }
    }
    return 0;
}

/* Resolves the names of the options; an unknown name keeps the default and is reported once, an empty one leaves
 * the button without a key. */
void sb_resolve_bindings(sdl_backend *backend, const oracles_sdl_options *options)
{
    for (unsigned i = 0; i < ORACLES_BINDINGS; i++) {
        const char *wanted = options && options->key_names[i] ? options->key_names[i] : oracles_sdl_default_key_names[i];
        if (!wanted[0]) { backend->keys[i] = SDLK_UNKNOWN; continue; }
        SDL_Keycode key = SDL_GetKeyFromName(wanted);
        if (key == SDLK_UNKNOWN) {
            SDL_Log("unknown key name '%s' for %s; using %s", wanted, oracles_sdl_binding_names[i], oracles_sdl_default_key_names[i]);
            key = SDL_GetKeyFromName(oracles_sdl_default_key_names[i]);
        }
        backend->keys[i] = key;
    }
    for (unsigned i = 0; i < 4; i++) {
        const char *wanted = options && options->pad_names[i] ? options->pad_names[i] : oracles_sdl_default_pad_names[i];
        if (!wanted[0]) { backend->pad[i] = SDL_GAMEPAD_BUTTON_INVALID; continue; }
        SDL_GamepadButton button = SDL_GetGamepadButtonFromString(wanted);
        if (button == SDL_GAMEPAD_BUTTON_INVALID) {
            SDL_Log("unknown controller button '%s'; using %s", wanted, oracles_sdl_default_pad_names[i]);
            button = SDL_GetGamepadButtonFromString(oracles_sdl_default_pad_names[i]);
        }
        backend->pad[i] = button;
    }
}

/* The item hotkeys' keys: an unknown or absent name leaves the slot without a key. */
void sb_resolve_hotkeys(sdl_backend *backend, const oracles_sdl_options *options)
{
    for (unsigned i = 0; i < ORACLES_SDL_HOTKEY_SLOTS; i++) {
        backend->hotkey_keys[i] = options && options->hotkey_key_names[i] ? SDL_GetKeyFromName(options->hotkey_key_names[i]) : SDLK_UNKNOWN;
        backend->hotkey_pad[i] = options && options->hotkey_pad_names[i] ? SDL_GetGamepadButtonFromString(options->hotkey_pad_names[i]) : SDL_GAMEPAD_BUTTON_INVALID;
        /* A key or a button the game already has stays the game's. */
        for (unsigned k = 0; k < ORACLES_BINDINGS; k++) if (backend->hotkey_keys[i] == backend->keys[k]) backend->hotkey_keys[i] = SDLK_UNKNOWN;
        for (unsigned k = 0; k < 4; k++) if (backend->hotkey_pad[i] == backend->pad[k]) backend->hotkey_pad[i] = SDL_GAMEPAD_BUTTON_INVALID;
        if (options && options->hotkey_key_names[i] && !options->hotkey_key_names[i][0]) backend->hotkey_keys[i] = SDLK_UNKNOWN;
        if (options && options->hotkey_pad_names[i] && !options->hotkey_pad_names[i][0]) backend->hotkey_pad[i] = SDL_GAMEPAD_BUTTON_INVALID;
        /* A trigger, which the game never reads: the slot's, no longer rewind's or turbo's. */
        const SDL_GamepadAxis axis = options && options->hotkey_pad_names[i] && options->hotkey_pad_names[i][0]
                                   ? SDL_GetGamepadAxisFromString(options->hotkey_pad_names[i]) : SDL_GAMEPAD_AXIS_INVALID;
        backend->hotkey_trigger[i] = axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER ? axis : SDL_GAMEPAD_AXIS_INVALID;
        backend->hotkey_trigger_held[i] = oracles_sdl_trigger_held(backend->hotkey_trigger[i]);
    }
    backend->hotkey_bind_b = options && options->hotkey_bind_b ? SDL_GetKeyFromName(options->hotkey_bind_b) : SDLK_UNKNOWN;
    backend->hotkey_bind_a = options && options->hotkey_bind_a ? SDL_GetKeyFromName(options->hotkey_bind_a) : SDLK_UNKNOWN;
}

static int key_is_down(SDL_Keycode key)
{
    if (key == SDLK_UNKNOWN) return 0;
    const SDL_Scancode code = SDL_GetScancodeFromKey(key, NULL);
    int count = 0;
    const bool *state = SDL_GetKeyboardState(&count);
    return code != SDL_SCANCODE_UNKNOWN && (int)code < count && state[code];
}

static void push_hotkey(sdl_backend *backend, unsigned slot, int pressed, int keyboard)
{
    const unsigned modifier = !keyboard ? 3u : !pressed ? 0u : key_is_down(backend->hotkey_bind_a) ? 2u : key_is_down(backend->hotkey_bind_b) ? 1u : 0u;
    sb_push_command(backend, ORACLES_COMMAND_HOTKEY + (int)(slot * 8u + modifier * 2u + (pressed ? 1u : 0u)));
}

static int translate_hotkey(const sdl_backend *backend, SDL_Keycode key, unsigned *slot)
{
    for (unsigned i = 0; i < ORACLES_SDL_HOTKEY_SLOTS; i++) if (key != SDLK_UNKNOWN && backend->hotkey_keys[i] == key) { *slot = i; return 1; }
    return 0;
}

static int translate_hotkey_button(const sdl_backend *backend, SDL_GamepadButton button, unsigned *slot)
{
    for (unsigned i = 0; i < ORACLES_SDL_HOTKEY_SLOTS; i++)
        if (backend->hotkey_pad[i] != SDL_GAMEPAD_BUTTON_INVALID && backend->hotkey_pad[i] == button) { *slot = i; return 1; }
    return 0;
}

/* The speed pairs: the game's B button held, then LB, rewinds; then RB, turbo, while both are held.  The shoulder
 * pressed with B is the pair's, not its item hotkey's, and its release too; B is let go in the game as the pair starts
 * (no sword held through it) and comes back with its next press.  B held, then R3, does what F3 does, and then L3
 * opens the pause menu, whatever L3 and R3 are bound to (an item hotkey's).  1 when the event is the pair's alone. */
static void push_menu(sdl_backend *backend, SDL_JoystickID id, const char *input);
static int speed_pair(sdl_backend *backend, SDL_GamepadButton pressed, int down, SDL_JoystickID id)
{
    const SDL_GamepadButton b = backend->pad[1];
    if (!backend->b_combos || b == SDL_GAMEPAD_BUTTON_INVALID) return 0;   /* b_combos=off: B and the others are their own */
    if (pressed == b) {
        backend->pair_b_held = down;
        if (down || !backend->pair_b_masked) return 0;
        backend->pair_b_masked = 0;   /* the game had its release when the pair started */
        return 1;
    }
    const unsigned bit = pressed == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER ? 1u : pressed == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER ? 2u
                       : pressed == SDL_GAMEPAD_BUTTON_LEFT_STICK ? 4u : pressed == SDL_GAMEPAD_BUTTON_RIGHT_STICK ? 8u : 0u;
    if (!bit) return 0;
    if (!down) {
        if (!(backend->pair_shoulders & bit)) return 0;
        backend->pair_shoulders &= ~bit;
        return 1;
    }
    if (!backend->pair_b_held) return 0;
    backend->pair_shoulders |= bit;
    if (!backend->pair_b_masked) {
        unsigned key;
        backend->pair_b_masked = 1;
        if (translate_controller_button(backend, b, &key)) sb_push_button(backend, key, 0);
    }
    if (bit == 4u) push_menu(backend, id, "b+leftstick");
    if (bit == 8u) sb_push_command(backend, ORACLES_COMMAND_TOGGLE_ENHANCED);
    return 1;
}

/* A trigger an item hotkey has. */
static int hotkey_trigger(const sdl_backend *backend, int axis)
{
    for (unsigned i = 0; i < ORACLES_SDL_HOTKEY_SLOTS; i++)
        if (axis != SDL_GAMEPAD_AXIS_INVALID && backend->hotkey_trigger[i] == axis) return 1;
    return 0;
}

/* A trigger of an item hotkey moved: its press past half the travel and its release below a quarter, as a button's. */
static int hotkey_trigger_moved(sdl_backend *backend, const SDL_Event *e)
{
    int ours = 0;
    for (unsigned i = 0; i < ORACLES_SDL_HOTKEY_SLOTS; i++) {
        if (backend->hotkey_trigger[i] == SDL_GAMEPAD_AXIS_INVALID || e->gaxis.axis != backend->hotkey_trigger[i]) continue;
        ours = 1;
        const int was = backend->hotkey_trigger_held[i];
        oracles_sdl_trigger_moved(e, backend->hotkey_trigger[i], &backend->hotkey_trigger_held[i]);
        if (backend->hotkey_trigger_held[i] != was) push_hotkey(backend, i, backend->hotkey_trigger_held[i], 0);
    }
    return ours;
}

/* The turbo's key and button or trigger, after the game's and the hotkeys': one of theirs stays theirs (the game reads
 * no trigger); an unknown name, none. */
void sb_resolve_turbo(sdl_backend *backend, const oracles_sdl_options *options)
{
    const char *key = options ? options->turbo_key_name : NULL, *pad = options ? options->turbo_pad_name : NULL;
    unsigned taken;
    int button = SDL_GAMEPAD_BUTTON_INVALID, axis = SDL_GAMEPAD_AXIS_INVALID;
    if (pad && pad[0] && !oracles_sdl_menu_input(pad, &button, &axis)) { button = SDL_GAMEPAD_BUTTON_INVALID; axis = SDL_GAMEPAD_AXIS_INVALID; }
    backend->turbo_key = key && key[0] ? SDL_GetKeyFromName(key) : SDLK_UNKNOWN;
    backend->turbo_pad = (SDL_GamepadButton)button;
    if (hotkey_trigger(backend, axis)) axis = SDL_GAMEPAD_AXIS_INVALID;
    backend->turbo_trigger = (SDL_GamepadAxis)axis;
    backend->turbo_trigger_held = oracles_sdl_trigger_held(axis);   /* held as it is named: a new press starts it */
    if (backend->turbo_key != SDLK_UNKNOWN && (translate_key(backend, backend->turbo_key, &taken) || translate_hotkey(backend, backend->turbo_key, &taken)))
        backend->turbo_key = SDLK_UNKNOWN;
    if (backend->turbo_pad != SDL_GAMEPAD_BUTTON_INVALID
        && (translate_controller_button(backend, backend->turbo_pad, &taken) || translate_hotkey_button(backend, backend->turbo_pad, &taken)))
        backend->turbo_pad = SDL_GAMEPAD_BUTTON_INVALID;
    oracles_turbo_set_mode(&backend->turbo, options && options->turbo_toggle);
}

int oracles_sdl_menu_input(const char *name, int *button, int *axis)
{
    *button = SDL_GAMEPAD_BUTTON_INVALID;
    *axis = SDL_GAMEPAD_AXIS_INVALID;
    if (!name || !name[0]) return 1;
    const SDL_GamepadAxis trigger = SDL_GetGamepadAxisFromString(name);
    if (trigger == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || trigger == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) { *axis = trigger; return 1; }
    *button = SDL_GetGamepadButtonFromString(name);
    return *button != SDL_GAMEPAD_BUTTON_INVALID;
}

int oracles_sdl_trigger_pressed(int value, int *held)
{
    const int was = *held;
    if (value > SDL_JOYSTICK_AXIS_MAX / 2) *held = 1;
    else if (value < SDL_JOYSTICK_AXIS_MAX / 4) *held = 0;
    return *held && !was;
}

int oracles_sdl_trigger_moved(const SDL_Event *event, int axis, int *held)
{
    if (event->type != SDL_EVENT_GAMEPAD_AXIS_MOTION || axis == SDL_GAMEPAD_AXIS_INVALID || event->gaxis.axis != axis) return 0;
    int value = event->gaxis.value, count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    for (int i = 0; i < count; i++) {
        SDL_Gamepad *pad = ids[i] == event->gaxis.which ? NULL : SDL_GetGamepadFromID(ids[i]);
        const int other = pad ? SDL_GetGamepadAxis(pad, (SDL_GamepadAxis)axis) : 0;
        if (other > value) value = other;
    }
    SDL_free(ids);
    return oracles_sdl_trigger_pressed(value, held);
}

int oracles_sdl_trigger_held(int axis)
{
    int count = 0, held = 0;
    SDL_JoystickID *ids = axis == SDL_GAMEPAD_AXIS_INVALID ? NULL : SDL_GetGamepads(&count);
    for (int i = 0; i < count && !held; i++) {
        SDL_Gamepad *pad = SDL_GetGamepadFromID(ids[i]);
        held = pad && SDL_GetGamepadAxis(pad, (SDL_GamepadAxis)axis) >= SDL_JOYSTICK_AXIS_MAX / 4;
    }
    SDL_free(ids);
    return held;
}

/* The menu's button or trigger, after the game's buttons and the hotkeys': a button of theirs, or of the d-pad, stays
 * theirs, as a hotkey's button the game has stays the game's, and Guide alone opens the menu; an unknown name keeps
 * the default.  The game reads no trigger. */
void sb_resolve_menu(sdl_backend *backend, const oracles_sdl_options *options)
{
    const char *wanted = options && options->menu_pad_name ? options->menu_pad_name : oracles_sdl_default_menu_pad_name;
    int button, axis;
    if (!oracles_sdl_menu_input(wanted, &button, &axis)) {
        SDL_Log("unknown controller button '%s' for the menu; using %s", wanted, oracles_sdl_default_menu_pad_name);
        oracles_sdl_menu_input(oracles_sdl_default_menu_pad_name, &button, &axis);
    }
    unsigned taken;
    const char *owner = NULL;
    if (button >= SDL_GAMEPAD_BUTTON_DPAD_UP && button <= SDL_GAMEPAD_BUTTON_DPAD_RIGHT) owner = "the d-pad's";
    else if (button != SDL_GAMEPAD_BUTTON_INVALID && translate_controller_button(backend, (SDL_GamepadButton)button, &taken)) owner = "the game's";
    else if (button != SDL_GAMEPAD_BUTTON_INVALID && translate_hotkey_button(backend, (SDL_GamepadButton)button, &taken)) owner = "an item hotkey's";
    else if (hotkey_trigger(backend, axis)) owner = "an item hotkey's";
    else if (button != SDL_GAMEPAD_BUTTON_INVALID && button == backend->turbo_pad) owner = "the turbo's";
    else if (axis != SDL_GAMEPAD_AXIS_INVALID && axis == backend->turbo_trigger) owner = "the turbo's";
    if (owner && backend->pause_menu) {
        fprintf(stderr, "oracles: menu_pad=%s is %s already and stays so: Guide alone opens the menu\n",
                button != SDL_GAMEPAD_BUTTON_INVALID ? SDL_GetGamepadStringForButton((SDL_GamepadButton)button)
                                                     : SDL_GetGamepadStringForAxis((SDL_GamepadAxis)axis), owner);
    }
    if (owner) { button = SDL_GAMEPAD_BUTTON_INVALID; axis = SDL_GAMEPAD_AXIS_INVALID; }
    backend->menu_pad = (SDL_GamepadButton)button;
    backend->menu_trigger = (SDL_GamepadAxis)axis;
    backend->menu_trigger_held = oracles_sdl_trigger_held(axis);
}

/* The menu's button or trigger, or Guide, went down on a controller: the pause, and which input of which controller
 * asked, for a device whose buttons are not those expected.  Without a pause menu (--rom) nothing: Escape alone ends
 * such a session, as before the controller had an Escape. */
static void push_menu(sdl_backend *backend, SDL_JoystickID id, const char *input)
{
    if (!backend->pause_menu) return;
    const char *name = SDL_GetGamepadNameForID(id);
    fprintf(stderr, "oracles: controller input %s of %s (%s) opens the pause menu\n", input, name ? name : "an unnamed controller",
            SDL_GetGamepadStringForType(SDL_GetGamepadTypeForID(id)));
    backend->menu_source = ORACLES_SDL_MENU_FROM_PAD;
    sb_push_event(backend, ORACLES_HOST_EVENT_PAUSE);
}

static int view_stick_waits;   /* R3 is held and has made no pair yet: its release is F3's */
static int menu_stick_waits;   /* L3 is held and has made no pair yet: its release opens the menu */

/* F8's trio: RB (R1) held, then L3 and R3 pressed in, in either order: the savestate written, then the game and the
 * launcher closed.  A stick pressed while RB is held (and B is not, speed_pair's) is the trio's, its release too, not
 * its item hotkey's nor the menu's or F3's.  1 when the event is the trio's alone. */
static int close_trio(sdl_backend *backend, SDL_GamepadButton pressed, int down)
{
    if (pressed == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) { backend->trio_rb_held = down; return 0; }
    const unsigned bit = pressed == SDL_GAMEPAD_BUTTON_LEFT_STICK ? 1u : pressed == SDL_GAMEPAD_BUTTON_RIGHT_STICK ? 2u : 0u;
    if (!bit) return 0;
    if (!down) {
        if (!(backend->trio_sticks & bit)) return 0;
        backend->trio_sticks &= ~bit;
        return 1;
    }
    if (!backend->trio_rb_held || backend->pair_b_held) return 0;
    backend->trio_sticks |= bit;
    menu_stick_waits = view_stick_waits = 0;
    if (backend->trio_sticks == 3u) {
        fprintf(stderr, "oracles: controller inputs rightshoulder+leftstick+rightstick: the savestate, then the game closes\n");
        sb_push_command(backend, ORACLES_COMMAND_SAVE_STATE_AND_CLOSE);
    }
    return 1;
}

/* Android's Back, said with the device it came from, as the activity saw it: a handheld's Back is often its built-in
 * controller's. */
static void push_android_back(sdl_backend *backend)
{
    char source[256];
    oracles_android_activity_text("backSource", source, sizeof source);
    fprintf(stderr, "oracles: Back of %s %s\n", source[0] ? source : "an unknown device", backend->pause_menu ? "opens the pause menu" : "ends the session");
    sb_push_event(backend, backend->pause_menu ? ORACLES_HOST_EVENT_PAUSE : ORACLES_HOST_EVENT_QUIT);
}

static void update_axis(sdl_backend *backend, unsigned negative, unsigned positive, Sint16 value)
{
    const unsigned wanted = value < -AXIS_THRESHOLD ? negative : value > AXIS_THRESHOLD ? positive : 0;
    const unsigned held = backend->axis_buttons & (negative | positive);
    if (held == wanted) return;
    if (held) sb_push_button(backend, held, 0);
    if (wanted) sb_push_button(backend, wanted, 1);
    backend->axis_buttons = (backend->axis_buttons & ~(negative | positive)) | wanted;
}

int oracles_sdl_focus_pauses(int on, int pause_menu, int held, int focused) { return on && pause_menu && !held && !focused; }

/* The pause a focus loss brings was asked by no device: its hints keep the one used last. */
static void focus_lost(sdl_backend *backend, const SDL_Event *e)
{
    if (!backend->window || e->window.windowID != SDL_GetWindowID(backend->window)) return;
    const int focused = (SDL_GetWindowFlags(backend->window) & SDL_WINDOW_INPUT_FOCUS) != 0;
    if (!oracles_sdl_focus_pauses(backend->focus_menu, backend->pause_menu, backend->hold_started_ns != 0, focused)) return;
    fprintf(stderr, "oracles: the game window lost the focus: pause menu\n");
    backend->menu_source = ORACLES_SDL_MENU_FROM_NONE;
    sb_push_event(backend, ORACLES_HOST_EVENT_PAUSE);
}

static void toggle_fullscreen(sdl_backend *backend)
{
    if (oracles_sdl_fullscreen_only()) return;
    backend->fullscreen = !backend->fullscreen;
    SDL_SetWindowFullscreen(backend->window, backend->fullscreen != 0);
}

/* A finger shows the game's buttons over the game and presses them (touch_controls.h); a key of the game, a controller's
 * button or its stick hide them, not Back, a media key or a pointer.  1 when the event was a finger's. */
static int touch_event(sdl_backend *backend, const SDL_Event *e)
{
    if (!backend->touch_enabled) return 0;
    unsigned now = backend->touch_buttons, button;
    int pause = 0;
    const int finger = oracles_touch_sdl_event(&backend->touch, backend->renderer, e, &now, &pause);
    if (!finger) {
        const int game = (e->type == SDL_EVENT_KEY_DOWN && (translate_key(backend, e->key.key, &button) || translate_hotkey(backend, e->key.key, &button)))
                         || e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN
                         || (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && (e->gaxis.value > AXIS_THRESHOLD || e->gaxis.value < -AXIS_THRESHOLD));
        if (!backend->touch.touch.shown || !game) return 0;
        oracles_touch_hide(&backend->touch.touch);
        now = 0;
    }
    for (unsigned bit = 1; bit <= ORACLES_KEY_START; bit <<= 1)
        if ((now ^ backend->touch_buttons) & bit) sb_push_button(backend, bit, (now & bit) != 0);
    backend->touch_buttons = now;
    /* At most a tick every 40 ms, about the shortest a vibrator clicks apart: fingers pressing together tick once. */
    if (finger && backend->touch.touch.tick && backend->touch_vibration
        && (!backend->touch_ticks || e->common.timestamp - backend->touch_tick_ns >= 40000000u)) {
        backend->touch_ticks++;
        backend->touch_tick_ns = e->common.timestamp;
        oracles_touch_sdl_tick();
    }
    if (pause && backend->pause_menu) { backend->menu_source = ORACLES_SDL_MENU_FROM_TOUCH; sb_push_event(backend, ORACLES_HOST_EVENT_PAUSE); }
    return finger;
}

/* The mouse whose move, button or wheel `e` is (SDL_TOUCH_MOUSEID: made by SDL of a finger, SDL_PEN_MOUSEID: of a
 * pen); 0 when it is no mouse's event. */
static int mouse_event(const SDL_Event *e, SDL_MouseID *which)
{
    switch (e->type) {
        case SDL_EVENT_MOUSE_MOTION: *which = e->motion.which; return 1;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP: *which = e->button.which; return 1;
        case SDL_EVENT_MOUSE_WHEEL: *which = e->wheel.which; return 1;
        default: return 0;
    }
}

/* The cursor shown again by a mouse, or by a pen where the cursor hides at all (on a desktop, or once a mouse was used);
 * a touch screen shows none and leaves it as it is.
 * Stamped as it is polled: an event's own time may run on another clock (Wayland's), and a move made while the game
 * stalled shows the cursor all the same. */
static void cursor_event(sdl_backend *backend, const SDL_Event *e)
{
    SDL_MouseID which;
    if (!mouse_event(e, &which) || which == SDL_TOUCH_MOUSEID) return;
    const uint64_t now = SDL_GetTicksNS();
    if (which == SDL_PEN_MOUSEID ? oracles_cursor_idle_pen(&backend->cursor, now) : oracles_cursor_idle_moved(&backend->cursor, now)) SDL_ShowCursor();
}

static void handle_event(sdl_backend *backend, const SDL_Event *e)
{
    unsigned button;
    cursor_event(backend, e);
    oracles_cursor_idle_event(e);
    /* The window lost the focus: the host holds the game until it has it again (pause_unfocused). */
    if (e->type == SDL_EVENT_WINDOW_FOCUS_LOST && backend->pause_unfocused && !backend->unfocused_pushed) {
        backend->unfocused_pushed = 1;
        sb_push_event(backend, ORACLES_HOST_EVENT_UNFOCUSED);
    }
    if (touch_event(backend, e)) { backend->last_input = ORACLES_SDL_MENU_FROM_TOUCH; return; }
    if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && (e->gaxis.value > AXIS_THRESHOLD || e->gaxis.value < -AXIS_THRESHOLD)))
        backend->last_input = ORACLES_SDL_MENU_FROM_PAD;
    /* The window's focus and screen changes, said on the standard error: on a device of two screens, the input follows
     * the screen that has the focus. */
    oracles_safe_area_event(backend->window, "game", e, &backend->touch.edges);
    if (e->type == SDL_EVENT_WINDOW_FOCUS_GAINED || e->type == SDL_EVENT_WINDOW_FOCUS_LOST || e->type == SDL_EVENT_WINDOW_DISPLAY_CHANGED)
        fprintf(stderr, "oracles: game window: %s\n", e->type == SDL_EVENT_WINDOW_FOCUS_GAINED ? "focus gained"
                : e->type == SDL_EVENT_WINDOW_FOCUS_LOST ? "focus lost" : "moved to another display");
    if (e->type == SDL_EVENT_WINDOW_FOCUS_LOST) {
        oracles_turbo_unfocused(&backend->turbo);   /* a key held when the focus went: its release goes elsewhere */
        focus_lost(backend, e);
    }
    switch (e->type) {
        case SDL_EVENT_QUIT: backend->window_closed = 1; sb_push_quit(backend); break;
        case SDL_EVENT_KEY_DOWN:
            if (e->key.repeat) break;
            if (ANDROID_BACK(e->key.key)) { backend->menu_source = ORACLES_SDL_MENU_FROM_BACK; push_android_back(backend); break; }
            backend->last_input = ORACLES_SDL_MENU_FROM_KEY;
            if (e->key.key == SDLK_ESCAPE) {
                backend->menu_source = ORACLES_SDL_MENU_FROM_KEY;
                sb_push_event(backend, backend->pause_menu ? ORACLES_HOST_EVENT_PAUSE : ORACLES_HOST_EVENT_QUIT);
                break;
            }
            if (e->key.key == SDLK_F11 || e->key.key == SDLK_GRAVE) { toggle_fullscreen(backend); break; }   /* ` too */
            if (e->key.key == SDLK_F2) { sb_push_command(backend, ORACLES_COMMAND_TOGGLE_COLOUR_CORRECTION); break; }
            if (e->key.key == SDLK_F3) { sb_push_command(backend, ORACLES_COMMAND_TOGGLE_ENHANCED); break; }
            if (e->key.key == SDLK_F5) { sb_push_command(backend, ORACLES_COMMAND_SAVE_STATE); break; }
            if (e->key.key == SDLK_F7) { sb_push_command(backend, ORACLES_COMMAND_LOAD_STATE); break; }
            /* F9 toggles the rewind, F10 turbo: the other one's press switches to it, the same one's stops it. */
            if (e->key.key == SDLK_F9 || e->key.key == SDLK_F10) {
                const int wanted = e->key.key == SDLK_F9 ? -1 : 1;
                backend->key_speed = backend->key_speed == wanted ? 0 : wanted;
                fprintf(stderr, "oracles: %s %s\n", wanted < 0 ? "F9: rewind" : "F10: turbo", backend->key_speed ? "on" : "off");
                break;
            }
            if (e->key.key == SDLK_F8) { if (!e->key.repeat) sb_push_command(backend, ORACLES_COMMAND_SAVE_STATE_AND_CLOSE); break; }
            if (translate_key(backend, e->key.key, &button)) sb_push_button(backend, button, 1);
            else if (translate_hotkey(backend, e->key.key, &button)) push_hotkey(backend, button, 1, 1);
            /* Not with Alt or the system's key: Alt+Tab leaves the window, it starts no turbo. */
            else if (e->key.key == backend->turbo_key && e->key.key != SDLK_UNKNOWN && !(e->key.mod & (SDL_KMOD_ALT | SDL_KMOD_GUI)))
                oracles_turbo_key(&backend->turbo, ORACLES_TURBO_KEYBOARD, 1);
            break;
        case SDL_EVENT_KEY_UP:
            if (translate_key(backend, e->key.key, &button)) sb_push_button(backend, button, 0);
            else if (translate_hotkey(backend, e->key.key, &button)) push_hotkey(backend, button, 0, 1);
            else if (e->key.key == backend->turbo_key && e->key.key != SDLK_UNKNOWN) oracles_turbo_key(&backend->turbo, ORACLES_TURBO_KEYBOARD, 0);
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP: {
            const SDL_GamepadButton pressed = (SDL_GamepadButton)oracles_sdl_pad_button(e);
            /* RB, then L3 and R3, are F8's: the savestate, then everything closed. */
            if (close_trio(backend, pressed, e->gbutton.down)) break;
            /* B held with a shoulder or a stick: speed_pair's. */
            if (speed_pair(backend, pressed, e->gbutton.down, e->gbutton.which)) break;
            /* L3 alone opens the menu where it is the menu's button (it is by default), as its release: it may become part
             * of RB, L3 and R3 (F8), and a press that opened the menu at once would never let that trio be made
             * from L3 first.  Released with no trio made meanwhile, it is the menu's. */
            if (pressed == SDL_GAMEPAD_BUTTON_LEFT_STICK && pressed == backend->menu_pad) {
                if (e->gbutton.down) menu_stick_waits = 1;
                else if (menu_stick_waits) { menu_stick_waits = 0; push_menu(backend, e->gbutton.which, SDL_GetGamepadStringForButton(pressed)); }
                break;
            }
            /* R3 alone is F3's, the wide world or the framed core, on release when neither Turbo nor a hotkey has it: it is
             * part of RB, L3 and R3 too.  L3 an item hotkey has is not the menu's (sb_resolve_menu) and comes to the hotkey. */
            if (pressed == SDL_GAMEPAD_BUTTON_RIGHT_STICK && pressed != backend->turbo_pad && pressed != backend->menu_pad && !translate_hotkey_button(backend, pressed, &button)) {
                if (e->gbutton.down) view_stick_waits = 1;
                else if (view_stick_waits) { view_stick_waits = 0; sb_push_command(backend, ORACLES_COMMAND_TOGGLE_ENHANCED); }
                break;
            }
            if (translate_controller_button(backend, pressed, &button)) sb_push_button(backend, button, e->gbutton.down);
            else if (translate_hotkey_button(backend, pressed, &button)) push_hotkey(backend, button, e->gbutton.down, 0);
            else if (pressed == backend->turbo_pad && pressed != SDL_GAMEPAD_BUTTON_INVALID) oracles_turbo_key(&backend->turbo, ORACLES_TURBO_PAD, e->gbutton.down);
            /* Escape's, never the game's: its release, perhaps after the pause, is nobody's. */
            else if ((pressed == backend->menu_pad || pressed == SDL_GAMEPAD_BUTTON_GUIDE) && e->gbutton.down)
                push_menu(backend, e->gbutton.which, SDL_GetGamepadStringForButton(pressed));
            break;
        }
        case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            if (e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) update_axis(backend, ORACLES_KEY_LEFT, ORACLES_KEY_RIGHT, e->gaxis.value);
            else if (e->gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) update_axis(backend, ORACLES_KEY_UP, ORACLES_KEY_DOWN, e->gaxis.value);
            else if (oracles_sdl_trigger_moved(e, backend->menu_trigger, &backend->menu_trigger_held))
                push_menu(backend, e->gaxis.which, SDL_GetGamepadStringForAxis((SDL_GamepadAxis)e->gaxis.axis));
            else if (backend->turbo_trigger != SDL_GAMEPAD_AXIS_INVALID && e->gaxis.axis == backend->turbo_trigger) {
                /* The turbo's trigger, pressed and let go as the menu's is: Hold's and Toggle's alike. */
                const int was = backend->turbo_trigger_held;
                oracles_sdl_trigger_moved(e, backend->turbo_trigger, &backend->turbo_trigger_held);
                if (backend->turbo_trigger_held != was) oracles_turbo_key(&backend->turbo, ORACLES_TURBO_PAD, backend->turbo_trigger_held);
            }
            /* A trigger an item hotkey has is that hotkey's; the others do nothing in a game. */
            else hotkey_trigger_moved(backend, e);
            break;
        case SDL_EVENT_GAMEPAD_ADDED:
        case SDL_EVENT_GAMEPAD_REMOVED:
            oracles_sdl_pads_event(&backend->pads, e);
            break;
        default: break;   /* a file or a text dropped on the window during the game: SDL keeps and frees its copy */
    }
}

int sb_sdl_poll_event(void *opaque, oracles_host_event *event, int *has_event)
{
    sdl_backend *backend = opaque;
    SDL_Event e;
    *has_event = 0;
    /* The pause a suspension brings was asked by no device: its hints keep the one used last. */
    if (backend->suspended) { backend->suspended = 0; backend->menu_source = ORACLES_SDL_MENU_FROM_NONE; sb_push_event(backend, ORACLES_HOST_EVENT_SUSPEND); }
    while (backend->pending_count == 0 && SDL_PollEvent(&e)) handle_event(backend, &e);
    if (oracles_cursor_idle_counting(&backend->cursor) && oracles_cursor_idle_due(&backend->cursor, SDL_GetTicksNS())) SDL_HideCursor();
    if (backend->pending_count == 0) return 1;
    *event = backend->pending[0];
    memmove(backend->pending, backend->pending + 1, (backend->pending_count - 1) * sizeof backend->pending[0]);
    backend->pending_count--;
    *has_event = 1;
    return 1;
}

/* The game held while its window is without the focus (ORACLES_HOST_EVENT_UNFOCUSED): the sound stops, the last frame
 * stays, and the events are still taken, so that the window can be closed, until the focus is back.  No frame runs
 * meanwhile; the time is left out of the presents' statistics, as a pause's. */
void sb_sdl_wait_focus(void *opaque)
{
    sdl_backend *backend = opaque;
    backend->unfocused_pushed = 0;
    if (!backend->window || (SDL_GetWindowFlags(backend->window) & SDL_WINDOW_INPUT_FOCUS)) return;   /* back already */
    fprintf(stderr, "oracles: game window: held without the focus\n");
    if (backend->audio) {
        SDL_PauseAudioStreamDevice(backend->audio);
        SDL_ClearAudioStream(backend->audio);
        backend->audio_started = 0;   /* sdl_queue_audio starts it again once its prebuffer is queued */
    }
    const uint64_t started = sb_sdl_monotonic_ns(backend);
    while (!backend->window_closed && !(SDL_GetWindowFlags(backend->window) & SDL_WINDOW_INPUT_FOCUS)) {
        SDL_Event e;
        /* A wait with an end: the focus is read from the window, whatever event said it or did not. */
        if (!SDL_WaitEventTimeout(&e, 250)) continue;
        do handle_event(backend, &e); while (!backend->window_closed && SDL_PollEvent(&e));
    }
    backend->unfocused_pushed = 0;   /* a loss seen while waiting was this one */
    for (unsigned i = 0; i < backend->pending_count;) {   /* and asks for no second wait */
        if (backend->pending[i].type != ORACLES_HOST_EVENT_UNFOCUSED) { i++; continue; }
        memmove(backend->pending + i, backend->pending + i + 1, (backend->pending_count - i - 1) * sizeof backend->pending[0]);
        backend->pending_count--;
    }
    if (backend->presents) backend->held_ns += sb_sdl_monotonic_ns(backend) - started;
    sb_sdl_speed_read(backend);
    fprintf(stderr, "oracles: game window: the game goes on\n");
}

/* The speed the player holds on a controller: the game's B button with LB rewinds, with RB is turbo (speed_pair); the
 * rewind wins.  Otherwise the keyboard's toggle, F9 rewind or F10 turbo. */
int sb_sdl_speed(void *opaque)
{
    const sdl_backend *backend = opaque;
    if (backend->pair_b_held && (backend->pair_shoulders & 1u)) return -1;
    if (backend->pair_b_held && (backend->pair_shoulders & 2u)) return 1;
    return backend->key_speed;   /* F9's or F10's toggle */
}

/* The buttons and triggers as they are now, where their moves were not seen: the session starting, a pause or a wait
 * ended.  A hotkey's trigger let go meanwhile is let go now. */
void sb_sdl_speed_read(sdl_backend *backend)
{
    /* The pairs start again from B's next press: the events name a face button by its label (oracles_sdl_pad_button),
     * which the controller's state read here would not. */
    backend->pair_b_held = backend->pair_b_masked = 0;
    backend->pair_shoulders = 0;
    backend->trio_rb_held = 0;
    backend->trio_sticks = 0;
    for (unsigned i = 0; i < ORACLES_SDL_HOTKEY_SLOTS; i++) {
        if (backend->hotkey_trigger[i] == SDL_GAMEPAD_AXIS_INVALID) continue;
        const int held = oracles_sdl_trigger_held(backend->hotkey_trigger[i]);
        if (backend->hotkey_trigger_held[i] && !held) push_hotkey(backend, i, 0, 0);
        backend->hotkey_trigger_held[i] = held;
    }
}
