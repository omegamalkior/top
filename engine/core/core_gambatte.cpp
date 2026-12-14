/* Gambatte (gambatte-core, the speedrunning community's fork) behind the core's interface (core_internal.h): the only
 * file of the product that includes Gambatte's header.  Gambatte is patched for it (third_party/gambatte/VERSION.md):
 * hooks with a context, one set per instance, the opcode's address, the raw palettes, and SameBoy's frames around a
 * screen turned off and on, so that every core ends the same frames.
 *
 * Its options are those of RetroArch's Gambatte core (gambatte-libretro) that mean something here: the colour
 * correction's mode (accurate, fast) and the frontlight's position, the dark filter, opposing directions, and the
 * hardware (a Game Boy Color, or a Game Boy Advance, which the Oracles tell apart). */
extern "C" {
#include "core_internal.h"
#include "cgb_boot_rom.h"
#include "colour.h"
}

#include <gambatte.h>
#include <blipper.h>

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>

#ifndef ORACLES_GAMBATTE_VERSION
#error "ORACLES_GAMBATTE_VERSION is defined by the build from third_party/gambatte/VERSION.md"
#endif

/* Gambatte's 2097152 Hz output (one stereo sample every two cycles), resampled at the host's rate each frame. */
#define GAMBATTE_SAMPLE_RATE 2097152.0
/* A run asks for at most this many samples: more than a frame's 35112, the frame hook ending each run first.  The same
 * whatever the host, so that the emulation does not depend on it.  runFor may run 2064 samples past what it asks. */
#define GAMBATTE_RUN_SAMPLES 36000u
#define GAMBATTE_AUDIO_CAPACITY (GAMBATTE_RUN_SAMPLES + 2064u + 64u)
/* Gambatte's mixing is louder than SameBoy's by 5.4 dB (the Oracles' music, measured: 1.864 times): brought to
 * SameBoy's level, as mGBA's is, so that the cores are as loud as each other. */
#define GAMBATTE_LEVEL (1.0 / 1.864)
/* RetroArch's Sinc resampler (gambatte-libretro, libretro.cpp): blipper, 32 taps, 64 phases, which brings the output
 * down to a 64th of its rate, 32768 Hz, band-limited.  RetroArch's frontend takes it from there to the device's rate;
 * here a windowed sinc does (SINC_*), at the rate the host asks each frame. */
#define BLIP_DECIMATION 64u
#define BLIP_RATE (GAMBATTE_SAMPLE_RATE / BLIP_DECIMATION)
#define BLIP_CAPACITY (GAMBATTE_AUDIO_CAPACITY / BLIP_DECIMATION + 8u)
/* blipper gives a note at 0.385 of its level (measured on square waves), which RetroArch plays as it is: here it is
 * brought back, then to SameBoy's level as the box filter's is. */
#define BLIP_LEVEL (GAMBATTE_LEVEL / 0.385)
#define SINC_HALF 12          /* the taps each side of the output's place */
#define SINC_TAPS (2 * SINC_HALF)
#define SINC_PHASES 512u      /* places between two source samples the window is tabled at, interpolated between */

namespace {

struct Gambatte {
    gambatte::GB *gb;
    gambatte::uint_least32_t video[ORACLES_SCREEN_PIXELS];      /* the frame being drawn, its colours raw RGB555 */
    gambatte::uint_least32_t audio[GAMBATTE_AUDIO_CAPACITY];
    uint32_t colours[ORACLES_COLOURS];                           /* RGB555 to the core's pixels, under the active pipeline */
    OraclesGambatteOptions options;
    unsigned keys;                                               /* ours, as last set */
    unsigned sample_rate_hz;                                     /* 0: no audio */
    double box_filled, box_left, box_right;                      /* the box filter of take_audio */
    double dc_left, dc_right;                                    /* the high-pass's memory */
    /* The Sinc resampler: blipper's two channels, their output of a run, and the windowed sinc after them: the last
     * SINC_TAPS samples at 32768 Hz (a ring, `sinc_at` the next place written) and the next output's place past the
     * sample SINC_HALF back, in source samples. */
    blipper_t *blip_left, *blip_right;
    int resampler;                                               /* the one in use: the options', or box without blipper's memory */
    int16_t blip_out[BLIP_CAPACITY * 2];
    float sinc_left[SINC_TAPS], sinc_right[SINC_TAPS];
    unsigned sinc_at;
    double sinc_phase;
    int no_video;
    int frame_ended;
    int gba_pending;                                             /* a GBA: B's bit 0 is set when the boot ROM hands over */
    /* Interframe blending (options.blend): the frame as drawn, the frames before it as drawn (a ring, `oldest` its
     * oldest), and whether that ring is to start again from the next frame (power on, a load, a change of blending). */
    uint32_t drawn[ORACLES_SCREEN_PIXELS];
    uint32_t past[4][ORACLES_SCREEN_PIXELS];
    unsigned oldest;
    int past_fresh;
};

Gambatte *gambatte_of(const OraclesCore *core) { return static_cast<Gambatte *>(core->backend); }

/* ---- colours: the launcher's pipeline, or RetroArch's Gambatte's -------------------------------------------------- */

/* RetroArch's dark filter (gambatte-libretro, video_libretro.cpp, darkenRgb): lighter colours darkened more. */
void darken(float &r, float &g, float &b, int level)
{
    const float luma = 0.2126f * r + 0.7152f * g + 0.0722f * b;
    float factor = 1.0f - (static_cast<float>(level) * 0.01f) * luma;
    if (factor < 0.0f) factor = 0.0f;
    r *= factor; g *= factor; b *= factor;
}

uint8_t widen5(unsigned x) { return static_cast<uint8_t>((x << 3) | (x >> 2)); }

uint32_t pack(unsigned r, unsigned g, unsigned b) { return 0xff000000u | (r << 16) | (g << 8) | b; }

/* One colour as RetroArch's Gambatte converts it (gambatte-libretro, video_libretro.cpp, gbcToRgb32): five bits a
 * channel, widened as the raw pipeline widens them.  brightness: the frontlight's (0.5 central, 1 above, 0 below). */
uint32_t retroarch_colour(unsigned rgb555, int correction, int fast, float brightness, int dark)
{
    const unsigned r = rgb555 & 0x1f, g = rgb555 >> 5 & 0x1f, b = rgb555 >> 10 & 0x1f;
    const float max = 31.0f, inv = 1.0f / 31.0f;
    unsigned rf = r, gf = g, bf = b;
    bool darkened = false;
    if (correction) {
        if (fast) {
            rf = ((r * 13) + (g * 2) + b) >> 4;
            gf = ((g * 3) + b) >> 2;
            bf = ((r * 3) + (g * 2) + (b * 11)) >> 4;
        } else {
            /* Pokefan531's "gold standard" GBC colour correction, as RetroArch's Gambatte has it. */
            const float target_gamma = 2.2f, display_gamma_inv = 1.0f / target_gamma, gamma = target_gamma - brightness;
            const float rl = std::pow(r * inv, gamma), gl = std::pow(g * inv, gamma), bl = std::pow(b * inv, gamma);
            float rc = 0.94f * (0.82f * rl + 0.24f * gl - 0.06f * bl);
            float gc = 0.94f * (0.125f * rl + 0.665f * gl + 0.21f * bl);
            float bc = 0.94f * (0.195f * rl + 0.075f * gl + 0.73f * bl);
            rc = rc > 0.0f ? rc : 0.0f; gc = gc > 0.0f ? gc : 0.0f; bc = bc > 0.0f ? bc : 0.0f;
            rc = std::pow(rc, display_gamma_inv); gc = std::pow(gc, display_gamma_inv); bc = std::pow(bc, display_gamma_inv);
            rc = rc > 1.0f ? 1.0f : rc; gc = gc > 1.0f ? 1.0f : gc; bc = bc > 1.0f ? 1.0f : bc;
            if (dark > 0) { darken(rc, gc, bc, dark); darkened = true; }
            rf = static_cast<unsigned>(rc * max + 0.5f) & 0x1f;
            gf = static_cast<unsigned>(gc * max + 0.5f) & 0x1f;
            bf = static_cast<unsigned>(bc * max + 0.5f) & 0x1f;
        }
    }
    if (dark > 0 && !darkened) {
        float rd = rf * inv, gd = gf * inv, bd = bf * inv;
        darken(rd, gd, bd, dark);
        rf = static_cast<unsigned>(rd * max + 0.5f) & 0x1f;
        gf = static_cast<unsigned>(gd * max + 0.5f) & 0x1f;
        bf = static_cast<unsigned>(bd * max + 0.5f) & 0x1f;
    }
    return pack(widen5(rf), widen5(gf), widen5(bf));
}

/* The table of the active pipeline.  The launcher's own (colour.c, equal to SameBoy's) unless RetroArch's mode is
 * chosen; its dark filter on 8 bits a channel. */
void fill_colours(OraclesCore *core)
{
    Gambatte *g = gambatte_of(core);
    const OraclesGambatteOptions &o = g->options;
    const int dark = o.dark_filter < 0 ? 0 : o.dark_filter > 50 ? 50 : o.dark_filter;
    const int correction = core->colour_correction;
    if (correction && o.colour_mode != ORACLES_GAMBATTE_COLOUR_LAUNCHER) {
        const float brightness = o.frontlight == ORACLES_GAMBATTE_FRONTLIGHT_ABOVE ? 1.0f
                               : o.frontlight == ORACLES_GAMBATTE_FRONTLIGHT_BELOW ? 0.0f : 0.5f;
        const int fast = o.colour_mode == ORACLES_GAMBATTE_COLOUR_FAST;
        for (unsigned c = 0; c < ORACLES_COLOURS; c++) g->colours[c] = retroarch_colour(c, 1, fast, brightness, dark);
        return;
    }
    oracles_colour_fill(g->colours, correction);
    if (!dark) return;
    for (unsigned c = 0; c < ORACLES_COLOURS; c++) {
        const uint32_t v = g->colours[c];
        float r = ((v >> 16) & 0xff) / 255.0f, gr = ((v >> 8) & 0xff) / 255.0f, b = (v & 0xff) / 255.0f;
        darken(r, gr, b, dark);
        g->colours[c] = pack(static_cast<unsigned>(r * 255.0f + 0.5f), static_cast<unsigned>(gr * 255.0f + 0.5f),
                             static_cast<unsigned>(b * 255.0f + 0.5f));
    }
}

/* ---- the hooks -------------------------------------------------------------------------------------------------- */

/* RetroArch's interframe blending (gambatte-libretro, libretro.cpp, blend_frames_*), on the converted colours: the
 * core's pixels are `drawn` blended with the frames before it. */
const float ghost_response[4] = { 0.333f, 0.333f * 0.333f, 0.333f * 0.333f * 0.333f, 0.333f * 0.333f * 0.333f * 0.333f };

void blend_frame(OraclesCore *core)
{
    Gambatte *g = gambatte_of(core);
    const int mode = g->options.blend;
    if (g->past_fresh) {   /* nothing before: the frame alone */
        for (unsigned f = 0; f < 4; f++) memcpy(g->past[f], g->drawn, sizeof g->drawn);
        g->oldest = 0;
        g->past_fresh = 0;
    }
    if (mode == ORACLES_GAMBATTE_BLEND_MIX) {
        uint32_t *prev = g->past[0];
        for (unsigned i = 0; i < ORACLES_SCREEN_PIXELS; i++) {
            const uint32_t c = g->drawn[i], p = prev[i];
            prev[i] = c;
            core->pixels[i] = 0xff000000u | ((((c & 0xfefefeu) >> 1) + ((p & 0xfefefeu) >> 1) + (c & p & 0x010101u)) & 0xffffffu);
        }
    } else if (mode == ORACLES_GAMBATTE_BLEND_GHOSTING_FAST) {
        uint32_t *prev = g->past[0];   /* here the frame shown last, blended */
        for (unsigned i = 0; i < ORACLES_SCREEN_PIXELS; i++) {
            const uint32_t c = g->drawn[i], p = prev[i];
            unsigned out = 0;
            for (int s = 0; s < 24; s += 8) {
                const float v = static_cast<float>((c >> s) & 0xffu) * 0.5f + static_cast<float>((p >> s) & 0xffu) * 0.5f;
                out |= (static_cast<unsigned>(v + 0.5f) & 0xffu) << s;
            }
            prev[i] = core->pixels[i] = 0xff000000u | out;
        }
    } else {
        const unsigned o = g->oldest;
        uint32_t *p4 = g->past[o], *p3 = g->past[(o + 1) & 3], *p2 = g->past[(o + 2) & 3], *p1 = g->past[(o + 3) & 3];
        for (unsigned i = 0; i < ORACLES_SCREEN_PIXELS; i++) {
            const uint32_t c = g->drawn[i], q1 = p1[i], q2 = p2[i], q3 = p3[i], q4 = p4[i];
            p4[i] = c;   /* the oldest's slot takes this frame: the most recent next time */
            unsigned out = 0;
            for (int s = 0; s < 24; s += 8) {
                float v = static_cast<float>((c >> s) & 0xffu);
                v += (static_cast<float>((q1 >> s) & 0xffu) - v) * ghost_response[0];
                v += (static_cast<float>((q2 >> s) & 0xffu) - v) * ghost_response[1];
                v += (static_cast<float>((q3 >> s) & 0xffu) - v) * ghost_response[2];
                v += (static_cast<float>((q4 >> s) & 0xffu) - v) * ghost_response[3];
                out |= (static_cast<unsigned>(v + 0.5f) & 0xffu) << s;
            }
            core->pixels[i] = 0xff000000u | out;
        }
        g->oldest = (o + 1) & 3;
    }
}

void white_frame(uint32_t *pixels, uint32_t white)
{
    for (unsigned i = 0; i < ORACLES_SCREEN_PIXELS; i++) pixels[i] = white;
}

/* The end of a frame, as SameBoy ends them (the patch cuts them): its image, then the hook. */
void on_frame(void *ctx, int type, bool white)
{
    OraclesCore *core = static_cast<OraclesCore *>(ctx);
    Gambatte *g = gambatte_of(core);
    g->frame_ended = 1;
    if (!g->no_video) {
        /* Blending, the frame drawn apart and the pixels made from it; else drawn into the pixels. */
        uint32_t *const to = g->options.blend ? g->drawn : core->pixels;
        if (white) white_frame(to, g->colours[0x7fffu]);
        else if (type != ORACLES_VBLANK_REPEAT)
            for (unsigned i = 0; i < ORACLES_SCREEN_PIXELS; i++) to[i] = g->colours[g->video[i] & 0x7fffu];
        if (g->options.blend) blend_frame(core);
    }
    if (core->hooks.on_vblank) core->hooks.on_vblank(core->hooks_opaque, static_cast<OraclesVblankType>(type));
}

void on_read(void *ctx, unsigned address)
{
    OraclesCore *core = static_cast<OraclesCore *>(ctx);
    core->hooks.on_read(core->hooks_opaque, static_cast<uint16_t>(address), static_cast<uint16_t>(gambatte_of(core)->gb->oraclesSp()));
}

void on_write(void *ctx, unsigned address, unsigned value)
{
    OraclesCore *core = static_cast<OraclesCore *>(ctx);
    core->hooks.on_write(core->hooks_opaque, static_cast<uint16_t>(address), static_cast<uint8_t>(value));
}

void arm(OraclesCore *core);

/* A GBA's boot ROM hands over with B's bit 0 set, which the free CGB boot ROM does not do: set at the first instruction
 * of the cartridge, $100, as the GBA's would have left it. */
void gba_handover(OraclesCore *core, unsigned pc)
{
    Gambatte *g = gambatte_of(core);
    if (pc != 0x100u) return;
    int regs[10];
    g->gb->getRegs(regs);
    regs[3] |= 1;   /* b */
    g->gb->setRegs(regs);
    g->gba_pending = 0;
    arm(core);
}

void on_execute(void *ctx, unsigned pc, unsigned opcode)
{
    OraclesCore *core = static_cast<OraclesCore *>(ctx);
    if (gambatte_of(core)->gba_pending) gba_handover(core, pc);
    if (core->hooks.on_execute)
        core->hooks.on_execute(core->hooks_opaque, static_cast<uint16_t>(pc), static_cast<uint8_t>(opcode),
                               static_cast<uint16_t>(gambatte_of(core)->gb->oraclesSp()));
}

/* Gambatte's hooks for the members set; the frame's always, which ends the runs. */
void arm(OraclesCore *core)
{
    Gambatte *g = gambatte_of(core);
    gambatte::OraclesHooks h;
    h.ctx = core;
    h.read = core->hooks.on_read ? on_read : 0;
    h.write = core->hooks.on_write ? on_write : 0;
    h.exec = core->hooks.on_execute || g->gba_pending ? on_execute : 0;
    h.frame = on_frame;
    g->gb->setOraclesHooks(h);
}

unsigned input(void *ctx)
{
    const Gambatte *g = static_cast<const Gambatte *>(ctx);
    unsigned k = g->keys;
    if (!g->options.allow_opposing) {
        /* Opposite directions held together as SameBoy gives them (core_mgba.c says why): right releases left, up
         * releases down. */
        if (k & ORACLES_KEY_RIGHT) k &= ~static_cast<unsigned>(ORACLES_KEY_LEFT);
        if (k & ORACLES_KEY_UP) k &= ~static_cast<unsigned>(ORACLES_KEY_DOWN);
    }
    /* Ours (right, left, up, down, A, B, select, start) to Gambatte's (A, B, select, start, right, left, up, down). */
    return ((k & 0x0fu) << 4) | ((k >> 4) & 0x0fu);
}

/* ---- the ops ---------------------------------------------------------------------------------------------------- */

/* The resampler the options name; Sinc makes blipper's two channels at its first use, and without the memory for them
 * the launcher's own goes on. */
void choose_resampler(Gambatte *g)
{
    int wanted = g->options.resampler == ORACLES_GAMBATTE_RESAMPLER_SINC ? ORACLES_GAMBATTE_RESAMPLER_SINC : ORACLES_GAMBATTE_RESAMPLER_BOX;
    if (wanted == ORACLES_GAMBATTE_RESAMPLER_SINC) {
        if (!g->blip_left) g->blip_left = blipper_new(32, 0.85, 6.5, BLIP_DECIMATION, BLIP_CAPACITY, NULL);
        if (!g->blip_right) g->blip_right = blipper_new(32, 0.85, 6.5, BLIP_DECIMATION, BLIP_CAPACITY, NULL);
        if (!g->blip_left || !g->blip_right) wanted = ORACLES_GAMBATTE_RESAMPLER_BOX;
    }
    if (wanted == g->resampler) return;
    g->resampler = wanted;
    /* Each starts from silence: what the other had gathered is not this one's. */
    g->box_filled = g->box_left = g->box_right = 0;
    g->dc_left = g->dc_right = 0;
    if (g->blip_left && g->blip_right) {
        blipper_reset(g->blip_left);
        blipper_reset(g->blip_right);
    }
    std::memset(g->sinc_left, 0, sizeof g->sinc_left);
    std::memset(g->sinc_right, 0, sizeof g->sinc_right);
    g->sinc_at = 0;
    g->sinc_phase = 0.0;
}

void destroy(OraclesCore *core)
{
    Gambatte *g = gambatte_of(core);
    blipper_free(g->blip_left);
    blipper_free(g->blip_right);
    delete g->gb;
    g->~Gambatte();
    std::free(g);
}

int set_joypad_bouncing(OraclesCore *, int enabled) { return enabled ? -1 : 0; }   /* Gambatte has no such emulation */

void set_keys(OraclesCore *core, unsigned key_mask) { gambatte_of(core)->keys = key_mask; }

void set_colour_correction(OraclesCore *core, int) { fill_colours(core); }

uint32_t convert_rgb555(const OraclesCore *core, uint16_t colour) { return gambatte_of(core)->colours[colour & 0x7fffu]; }

void set_sample_rate(OraclesCore *core, unsigned sample_rate_hz)
{
    Gambatte *g = gambatte_of(core);
    if (g->sample_rate_hz) g->sample_rate_hz = sample_rate_hz;
}

int16_t clamp16(double v) { return static_cast<int16_t>(v > 32767.0 ? 32767 : v < -32768.0 ? -32768 : (v < 0 ? v - 0.5 : v + 0.5)); }

/* A run's samples at the host's rate: each output sample the mean of the source samples its period covers (the box
 * filter core_mgba.c describes), after a high-pass as the hardware's, so that no DC offset reaches the host. */
void take_audio(OraclesCore *core, size_t count)
{
    Gambatte *g = gambatte_of(core);
    if (!g->sample_rate_hz) return;
    const double period = GAMBATTE_SAMPLE_RATE / g->sample_rate_hz;
    const double scale = GAMBATTE_LEVEL / period;
    /* The CGB's capacitor, per sample of two cycles (SameBoy's GB_HIGHPASS_ACCURATE: 0.999958 a cycle). */
    const double charge = 0.999916;
    for (size_t i = 0; i < count; i++) {
        const gambatte::uint_least32_t s = g->audio[i];
        const double in_left = static_cast<int16_t>(s & 0xffffu), in_right = static_cast<int16_t>(s >> 16);
        const double left = in_left - g->dc_left, right = in_right - g->dc_right;
        g->dc_left = in_left - left * charge;
        g->dc_right = in_right - right * charge;
        double weight = 1.0;
        while (g->box_filled + weight >= period) {
            const double part = period - g->box_filled;
            oracles_core_push_audio(core, clamp16((g->box_left + part * left) * scale), clamp16((g->box_right + part * right) * scale));
            weight -= part;
            g->box_filled = 0;
            g->box_left = g->box_right = 0;
        }
        g->box_left += weight * left;
        g->box_right += weight * right;
        g->box_filled += weight;
    }
}

/* The windowed sinc's table: for each of SINC_PHASES + 1 places between two source samples, the weights of the
 * SINC_TAPS samples around it (a Kaiser window, beta 9), each row normalised to 1. */
struct SincTable {
    float w[SINC_PHASES + 1][SINC_TAPS];
    static double bessel_i0(double x)
    {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 40; k++) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; }
        return sum;
    }
    SincTable()
    {
        const double pi = 3.14159265358979323846, beta = 9.0, i0_beta = bessel_i0(beta);
        for (unsigned p = 0; p <= SINC_PHASES; p++) {
            const double phase = static_cast<double>(p) / SINC_PHASES;
            double row[SINC_TAPS], total = 0.0;
            for (int t = 0; t < SINC_TAPS; t++) {
                /* The sample t of the window lies (t - SINC_HALF + 1) - phase source samples from the output. */
                const double d = (t - SINC_HALF + 1) - phase, r = d / SINC_HALF;
                const double window = r <= -1.0 || r >= 1.0 ? 0.0 : bessel_i0(beta * std::sqrt(1.0 - r * r)) / i0_beta;
                const double sinc = std::fabs(d) < 1e-9 ? 1.0 : std::sin(pi * d) / (pi * d);
                row[t] = sinc * window;
                total += row[t];
            }
            for (int t = 0; t < SINC_TAPS; t++) w[p][t] = static_cast<float>(row[t] / total);
        }
    }
};

const SincTable &sinc_table()
{
    static SincTable table;   /* made once, at the first sound */
    return table;
}

/* A run's samples through RetroArch's Sinc: blipper to 32768 Hz, then the windowed sinc to the host's rate, at
 * BLIP_LEVEL. */
void take_audio_sinc(OraclesCore *core, size_t count)
{
    Gambatte *g = gambatte_of(core);
    if (!g->sample_rate_hz) return;
    /* Gambatte's samples are a left and a right int16 in each 32 bits, the left first in memory on this byte order as
     * on RetroArch's. */
    const int16_t *in = reinterpret_cast<const int16_t *>(g->audio);
    blipper_push_samples(g->blip_left, in, static_cast<unsigned>(count), 2);
    blipper_push_samples(g->blip_right, in + 1, static_cast<unsigned>(count), 2);
    unsigned avail = blipper_read_avail(g->blip_left);
    if (avail > BLIP_CAPACITY) avail = BLIP_CAPACITY;
    blipper_read(g->blip_left, g->blip_out, avail, 2);
    blipper_read(g->blip_right, g->blip_out + 1, avail, 2);
    const SincTable &table = sinc_table();
    const double step = BLIP_RATE / g->sample_rate_hz;   /* source samples per output sample */
    for (unsigned i = 0; i < avail; i++) {
        g->sinc_left[g->sinc_at] = static_cast<float>(g->blip_out[i * 2]);
        g->sinc_right[g->sinc_at] = static_cast<float>(g->blip_out[i * 2 + 1]);
        g->sinc_at = (g->sinc_at + 1) % SINC_TAPS;   /* now the oldest sample's place */
        while (g->sinc_phase < 1.0) {
            const double place = g->sinc_phase * SINC_PHASES;
            const unsigned p = static_cast<unsigned>(place);
            const float mix = static_cast<float>(place - p);
            const float *w0 = table.w[p], *w1 = table.w[p + 1];
            float left = 0.0f, right = 0.0f;
            for (int t = 0; t < SINC_TAPS; t++) {
                const float w = w0[t] + (w1[t] - w0[t]) * mix;
                const unsigned at = (g->sinc_at + static_cast<unsigned>(t)) % SINC_TAPS;
                left += w * g->sinc_left[at];
                right += w * g->sinc_right[at];
            }
            oracles_core_push_audio(core, clamp16(BLIP_LEVEL * left), clamp16(BLIP_LEVEL * right));
            g->sinc_phase += step;
        }
        g->sinc_phase -= 1.0;
    }
}

void run_frame(OraclesCore *core)
{
    Gambatte *g = gambatte_of(core);
    g->frame_ended = 0;
    while (!g->frame_ended) {
        std::size_t samples = GAMBATTE_RUN_SAMPLES;
        g->gb->runFor(g->no_video ? 0 : g->video, ORACLES_SCREEN_WIDTH, g->audio, samples);
        if (g->resampler == ORACLES_GAMBATTE_RESAMPLER_SINC) take_audio_sinc(core, samples);
        else take_audio(core, samples);
    }
}

size_t sram_size(OraclesCore *core) { return gambatte_of(core)->gb->getSavedataLength(); }

int load_sram(OraclesCore *core, const uint8_t *buffer, size_t)
{
    gambatte_of(core)->gb->loadSavedata(reinterpret_cast<const char *>(buffer));
    return 0;
}

int save_sram(OraclesCore *core, uint8_t *buffer, size_t)
{
    gambatte_of(core)->gb->saveSavedata(reinterpret_cast<char *>(buffer));
    return 0;
}

size_t state_size(OraclesCore *core) { return gambatte_of(core)->gb->oraclesStateSize(); }

int save_state(OraclesCore *core, uint8_t *buffer, size_t size)
{
    return gambatte_of(core)->gb->oraclesSaveState(reinterpret_cast<char *>(buffer), size) ? 0 : -1;
}

int load_state(OraclesCore *core, const uint8_t *buffer, size_t size)
{
    Gambatte *g = gambatte_of(core);
    if (size != state_size(core)) return -1;
    if (!g->gb->oraclesLoadState(reinterpret_cast<const char *>(buffer), size)) return -1;
    if (g->gba_pending) { g->gba_pending = 0; arm(core); }   /* the state's own hardware */
    g->past_fresh = 1;
    return 0;
}

uint8_t *memory(OraclesCore *core, OraclesCoreRegion region, size_t *size, uint16_t *bank)
{
    std::size_t length = 0;
    unsigned current = 0;
    unsigned char *data = static_cast<unsigned>(region) <= ORACLES_CORE_OBJ_PALETTES
                        ? gambatte_of(core)->gb->oraclesArea(static_cast<int>(region), &length, &current) : 0;
    if (!data) length = 0, current = 0;
    if (size) *size = length;
    if (bank) *bank = static_cast<uint16_t>(current);
    return data;
}

uint8_t peek(OraclesCore *core, uint16_t address) { return gambatte_of(core)->gb->oraclesPeek(address); }

/* Gambatte's PPU reads its VRAM as it draws: the bytes are written in place. */
void write_vram(OraclesCore *core, size_t offset, const uint8_t *bytes, size_t count)
{
    std::size_t size = 0;
    unsigned char *vram = gambatte_of(core)->gb->oraclesArea(ORACLES_CORE_VRAM, &size, 0);
    if (vram && offset + count <= size) std::memcpy(vram + offset, bytes, count);
}

/* Gambatte's sprite mapper keeps its own copy of the OAM, which only the bus's writes update: one written in place
 * is told to it, or the LCD would go on drawing the sprites where they were. */
void oam_written(OraclesCore *core) { gambatte_of(core)->gb->oraclesOamChanged(); }

OraclesCoreRegisters registers(const OraclesCore *core)
{
    int r[10];   /* pc, sp, a, b, c, d, e, f, h, l */
    gambatte_of(core)->gb->getRegs(r);
    OraclesCoreRegisters out;
    out.af = static_cast<uint16_t>((r[2] & 0xff) << 8 | (r[7] & 0xf0));
    out.bc = static_cast<uint16_t>((r[3] & 0xff) << 8 | (r[4] & 0xff));
    out.de = static_cast<uint16_t>((r[5] & 0xff) << 8 | (r[6] & 0xff));
    out.hl = static_cast<uint16_t>((r[8] & 0xff) << 8 | (r[9] & 0xff));
    out.sp = static_cast<uint16_t>(r[1]);
    out.pc = static_cast<uint16_t>(r[0]);
    return out;
}

void set_registers(OraclesCore *core, const OraclesCoreRegisters *in)
{
    int r[10];
    r[0] = in->pc; r[1] = in->sp;
    r[2] = in->af >> 8; r[7] = in->af & 0xf0;
    r[3] = in->bc >> 8; r[4] = in->bc & 0xff;
    r[5] = in->de >> 8; r[6] = in->de & 0xff;
    r[8] = in->hl >> 8; r[9] = in->hl & 0xff;
    gambatte_of(core)->gb->setRegs(r);
}

void hooks_changed(OraclesCore *core) { arm(core); }

}   // namespace

extern "C" int oracles_core_gambatte_init(OraclesCore *core, const uint8_t *rom, size_t rom_size, const OraclesCoreOptions *options)
{
    void *memory_block = std::calloc(1, sizeof(Gambatte));
    if (!memory_block) return -1;
    Gambatte *g = new (memory_block) Gambatte();
    g->gb = new (std::nothrow) gambatte::GB();
    if (!g->gb) { g->~Gambatte(); std::free(g); return -1; }
    core->backend = g;
    if (options) g->options = options->gambatte;
    g->no_video = options && options->no_video;
    /* The free boot ROM first (the load resets the machine through it), then the ROM, as a CGB's whatever its header,
     * and no .sav written by Gambatte itself: the launcher keeps the cartridge RAM. */
    g->gb->loadBios(reinterpret_cast<const char *>(oracles_cgb_boot_rom), oracles_cgb_boot_rom_size);
    if (g->gb->load(reinterpret_cast<const char *>(rom), rom_size, gambatte::GB::CGB_MODE | gambatte::GB::READONLY_SAV) != 0) {
        destroy(core);
        core->backend = NULL;
        return -1;
    }
    /* Gambatte's PPU writes the raw RGB555 colour; the frame is converted when it ends, under the active pipeline. */
    struct Identity {
        unsigned table[ORACLES_COLOURS];
        Identity() { for (unsigned c = 0; c < ORACLES_COLOURS; c++) table[c] = c; }
    };
    static Identity identity;   /* made once, the ghost's threads waiting for it */
    g->gb->setCgbPalette(identity.table);
    g->gb->setInputGetter(input, g);
    /* The work RAM and the HRAM cleared, as SameBoy powers on with its randomness off: Gambatte fills them with a
     * pattern of real hardware, which the game clears itself, but whose untouched bytes would set the cores apart. */
    std::size_t size = 0;
    if (unsigned char *wram = g->gb->oraclesArea(ORACLES_CORE_WRAM, &size, 0)) std::memset(wram, 0, size);
    if (unsigned char *hram = g->gb->oraclesArea(ORACLES_CORE_HRAM, &size, 0)) std::memset(hram, 0, size);
    g->gba_pending = g->options.gba != 0;
    g->past_fresh = 1;
    oracles_core_set_colour_correction(core, options && options->colour_correction);
    g->sample_rate_hz = options ? options->sample_rate_hz : 0;
    choose_resampler(g);
    arm(core);
    return 0;
}

extern "C" void oracles_core_gambatte_set_options(OraclesCore *core, const OraclesGambatteOptions *options)
{
    Gambatte *g = gambatte_of(core);
    const int gba_pending = g->gba_pending;
    if (options->blend != g->options.blend) {
        /* Blending starts from the frame shown; ending it, the frame drawn last is shown as it was drawn. */
        if (!g->options.blend) memcpy(g->drawn, core->pixels, sizeof g->drawn);
        else memcpy(core->pixels, g->drawn, sizeof g->drawn);
        g->past_fresh = 1;
    }
    g->options = *options;
    g->gba_pending = gba_pending;   /* the hardware is chosen at power on */
    choose_resampler(g);
    fill_colours(core);
}

static int clean_sound(OraclesCore *, int enabled) { return enabled ? -1 : 0; }
static int booting(OraclesCore *core) { return !(peek(core, 0xff50u) & 1u); }

extern "C" const OraclesCoreOps oracles_core_gambatte_ops = {
    destroy, set_joypad_bouncing, clean_sound, set_keys, booting, set_colour_correction, convert_rgb555, set_sample_rate, run_frame,
    sram_size, load_sram, save_sram, state_size, save_state, load_state, memory, peek, write_vram, registers, set_registers,
    hooks_changed, "gambatte-" ORACLES_GAMBATTE_VERSION, oam_written,
};
