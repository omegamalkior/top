/* A graphics patch played over an original ROM: a BPS patch that redraws something of the game (Link's sprites, say)
 * and changes no code, kept beside the launcher and put into the image a session plays, in memory, the user's ROM
 * never written.
 *
 * The session's ROM stays the original the port knows: it is identified, by its SHA-1, before the patch is looked at,
 * so every profile, the Enhanced view, the hotkeys, the cheats, the mods, the languages and the savestates are those of
 * the original, and a savestate taken with the patch loads without it and the other way round.
 *
 * The patch is applied to the ROM as read, where its three checksums hold (bps.h), and what it changed is kept as two
 * images, before and after.  Once the session has composed its image (a mod's houses, a language), each byte the
 * patch changed is put there if the composition left it as the original had it: a byte something else rewrote is
 * left to it. */
#ifndef ORACLES_GRAPHICS_PATCH_H
#define ORACLES_GRAPHICS_PATCH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OraclesGraphicsPatch {
    uint8_t *before, *after;   /* the ROM as read and as patched; NULL without a patch */
    size_t size;               /* of both: a patch that changes the size is refused */
    size_t changed;            /* the bytes that differ */
    size_t first, last;        /* the first and last offsets that differ */
} OraclesGraphicsPatch;

/* Applies the patch of `patch_path` to `rom`, the original as read.  0 with the two images kept; -1 with the reason
 * (no such file, not a BPS patch, made for another ROM, a patch that changes the size or nothing). */
int oracles_graphics_patch_read(OraclesGraphicsPatch *patch, const char *patch_path, const uint8_t *rom, size_t size,
                                char *error, size_t error_capacity);

/* Puts the patch's bytes into `image`, the session's composed image: the bytes put; in *kept, when not NULL, those
 * left because the image no longer has the original's byte there. */
size_t oracles_graphics_patch_put(const OraclesGraphicsPatch *patch, uint8_t *image, size_t image_size, size_t *kept);

void oracles_graphics_patch_free(OraclesGraphicsPatch *patch);

#ifdef __cplusplus
}
#endif

#endif
