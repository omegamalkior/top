/* The rewind's history (rewind.h): states pushed come back in reverse, byte for byte, through their differences;
 * its bounds let the oldest go; and on a core, the states of a game's frames are small to keep and rewinding plays
 * the same pictures backwards. */
#include "core.h"
#include "rewind.h"
#include "state.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int failures;
#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

static uint32_t seed = 12345u;
static uint32_t next(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }

static uint8_t *copy(const uint8_t *bytes, size_t size) { uint8_t *c = malloc(size ? size : 1); memcpy(c, bytes, size); return c; }

static void bytes_round_trip(void)
{
    enum { STATES = 300, SIZE = 5000 };
    static uint8_t states[STATES][SIZE];
    for (unsigned i = 0; i < SIZE; i++) states[0][i] = (uint8_t)next();
    for (unsigned s = 1; s < STATES; s++) {
        memcpy(states[s], states[s - 1], SIZE);
        const unsigned changes = s % 7 == 0 ? SIZE : next() % 40;        /* now and then everything changes */
        for (unsigned c = 0; c < changes; c++) states[s][changes == SIZE ? c : next() % SIZE] = (uint8_t)next();
        if (s % 11 == 0) memset(states[s] + SIZE - 100, states[s - 1][0], 100);   /* runs at the end */
        if (s % 13 == 0) states[s][0] ^= 1u, states[s][SIZE - 1] ^= 1u;           /* the two ends */
    }
    OraclesRewind *r = oracles_rewind_start(STATES, 0);
    CHECK(r != NULL);
    size_t size = 99;
    int oldest = 0;
    CHECK(oracles_rewind_back(r, &size, &oldest) == NULL && size == 0);
    for (unsigned s = 0; s < STATES; s++) CHECK(oracles_rewind_push(r, copy(states[s], SIZE), SIZE) == 0);
    CHECK(oracles_rewind_states(r) == STATES);
    for (int s = STATES - 2; s >= 0; s--) {
        const uint8_t *state = oracles_rewind_back(r, &size, &oldest);
        CHECK(state && size == SIZE && !oldest && !memcmp(state, states[s], SIZE));
    }
    /* Nothing before the first: it comes again, said the oldest. */
    const uint8_t *state = oracles_rewind_back(r, &size, &oldest);
    CHECK(state && oldest && !memcmp(state, states[0], SIZE) && oracles_rewind_states(r) == 1);
    /* Back, then forward again from there: the history goes on from the state gone back to. */
    for (unsigned s = 1; s < 50; s++) CHECK(oracles_rewind_push(r, copy(states[s], SIZE), SIZE) == 0);
    for (unsigned k = 0; k < 20; k++) state = oracles_rewind_back(r, &size, &oldest);
    CHECK(state && !memcmp(state, states[29], SIZE));
    CHECK(oracles_rewind_push(r, copy(states[200], SIZE), SIZE) == 0);
    state = oracles_rewind_back(r, &size, &oldest);
    CHECK(state && !memcmp(state, states[29], SIZE));
    /* A state of another size is kept whole. */
    CHECK(oracles_rewind_push(r, copy(states[5], 1234), 1234) == 0);
    CHECK(oracles_rewind_push(r, copy(states[6], SIZE), SIZE) == 0);
    state = oracles_rewind_back(r, &size, &oldest);
    CHECK(state && size == 1234 && !memcmp(state, states[5], 1234));
    state = oracles_rewind_back(r, &size, &oldest);
    CHECK(state && size == SIZE && !memcmp(state, states[29], SIZE));
    oracles_rewind_stop(r);

    /* Bounded in states: the oldest are let go. */
    r = oracles_rewind_start(10, 0);
    for (unsigned s = 0; s < 100; s++) CHECK(oracles_rewind_push(r, copy(states[s], SIZE), SIZE) == 0);
    CHECK(oracles_rewind_states(r) == 10);
    for (int s = 98; s >= 90; s--) { state = oracles_rewind_back(r, &size, &oldest); CHECK(state && !oldest && !memcmp(state, states[s], SIZE)); }
    state = oracles_rewind_back(r, &size, &oldest);
    CHECK(state && oldest && !memcmp(state, states[90], SIZE));
    oracles_rewind_stop(r);
    /* Bounded in bytes. */
    r = oracles_rewind_start(1000, 3 * SIZE);
    for (unsigned s = 0; s < 100; s++) CHECK(oracles_rewind_push(r, copy(states[s], SIZE), SIZE) == 0);
    CHECK(oracles_rewind_bytes(r) <= 4u * SIZE + SIZE / 4 + 64 && oracles_rewind_states(r) >= 2 && oracles_rewind_states(r) < 100);
    state = oracles_rewind_back(r, &size, &oldest);
    CHECK(state && !memcmp(state, states[98], SIZE));
    oracles_rewind_clear(r);
    CHECK(oracles_rewind_states(r) == 0 && oracles_rewind_back(r, &size, &oldest) == NULL);
    oracles_rewind_stop(r);
}

static uint64_t hash_pixels(const uint32_t *pixels)
{
    uint64_t h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < ORACLES_SCREEN_PIXELS; i++) { h ^= pixels[i]; h *= 0x100000001b3ull; }
    return h;
}

static OraclesCore *make_core(OraclesCoreKind kind)
{
    const size_t size = 1024u * 1024u;
    uint8_t *rom = calloc(size, 1);
    memcpy(rom + 0x134, "ZELDA NAYRU", 11);
    rom[0x143] = 0xc0; rom[0x147] = 0x1b; rom[0x148] = 0x05; rom[0x149] = 0x02;
    /* $0100: nop ; jp $0150.  $0150: ld hl,$c000 ; inc (hl) ; jr -3 : the state changes every frame. */
    rom[0x100] = 0x00; rom[0x101] = 0xc3; rom[0x102] = 0x50; rom[0x103] = 0x01;
    rom[0x150] = 0x21; rom[0x151] = 0x00; rom[0x152] = 0xc0; rom[0x153] = 0x34; rom[0x154] = 0x18; rom[0x155] = 0xfd;
    const OraclesCoreOptions options = { 0, 0, kind, 0, { 0 } };
    OraclesCore *core = oracles_core_create(rom, size, &options);
    free(rom);
    return core;
}

/* A game's frames on a core: each frame's state pushed; stepping back and loading gives, frame by frame, the state
 * that was, so the frame played from it shows the picture that followed it the first time. */
static void core_rewind(OraclesCoreKind kind, const char *name)
{
    enum { FRAMES = 240 };
    OraclesCore *core = make_core(kind);
    CHECK(core != NULL);
    if (!core) return;
    const OraclesStateInfo info = { "ages", "0123456789abcdef0123456789abcdef01234567", "", NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0 };
    char error[256];
    OraclesRewind *r = oracles_rewind_start(FRAMES + 8, 0);
    static uint64_t after[FRAMES + 1];   /* the picture of the frame played from state s */
    for (unsigned i = 0; i < 120; i++) oracles_core_run_frame(core);
    size_t state_size = 0;
    const clock_t started = clock();
    for (unsigned s = 0; s < FRAMES; s++) {
        uint8_t *state = NULL;
        CHECK(oracles_state_serialize(core, &info, &state, &state_size, error, sizeof error) == 0);
        CHECK(oracles_rewind_push(r, state, state_size) == 0);
        oracles_core_run_frame(core);
        after[s] = hash_pixels(oracles_core_pixels(core));
    }
    const double ms = 1000.0 * (double)(clock() - started) / CLOCKS_PER_SEC / FRAMES;
    printf("test_rewind: %s: a state of %zu bytes; %u frames kept in %zu bytes (%zu a frame); %.3f ms a frame to run, save and keep\n",
           name, state_size, (unsigned)FRAMES, oracles_rewind_bytes(r), (oracles_rewind_bytes(r) - state_size) / (FRAMES - 1), ms);
    CHECK(oracles_rewind_bytes(r) < state_size * 8);   /* far from FRAMES whole states */
    for (int s = FRAMES - 2; s >= 0; s--) {
        size_t size = 0;
        int oldest = 0;
        const uint8_t *state = oracles_rewind_back(r, &size, &oldest);
        CHECK(state && !oldest);
        uint8_t *host = NULL;
        size_t host_size = 0;
        CHECK(state && oracles_state_deserialize(core, &info, state, size, &host, &host_size, error, sizeof error) == 0);
        free(host);
        oracles_core_run_frame(core);
        CHECK(hash_pixels(oracles_core_pixels(core)) == after[s]);
    }
    oracles_rewind_stop(r);
    oracles_core_destroy(core);
}

int main(void)
{
    bytes_round_trip();
    core_rewind(ORACLES_CORE_SAMEBOY, "SameBoy");
    core_rewind(ORACLES_CORE_MGBA, "mGBA");
    if (failures) { fprintf(stderr, "test_rewind: %d failure(s)\n", failures); return 1; }
    printf("test_rewind: ok\n");
    return 0;
}
