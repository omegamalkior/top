#include "graphics_patch.h"

#include "bps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int oracles_graphics_patch_read(OraclesGraphicsPatch *patch, const char *patch_path, const uint8_t *rom, size_t size,
                                char *error, size_t error_capacity)
{
    memset(patch, 0, sizeof *patch);
    size_t file_size = 0, target_size = 0;
    uint8_t *file = oracles_bps_read_file(patch_path, &file_size, error, error_capacity);
    if (!file) return -1;
    uint8_t *after = oracles_bps_apply(rom, size, file, file_size, &target_size, error, error_capacity);
    free(file);
    if (!after) return -1;
    if (target_size != size) {
        free(after);
        snprintf(error, error_capacity, "the patch changes the ROM's size (%zu bytes to %zu): not a graphics patch", size, target_size);
        return -1;
    }
    uint8_t *before = malloc(size ? size : 1);
    if (!before) { free(after); snprintf(error, error_capacity, "out of memory"); return -1; }
    memcpy(before, rom, size);
    size_t changed = 0, first = 0, last = 0;
    for (size_t i = 0; i < size; i++) {
        if (before[i] == after[i]) continue;
        if (!changed) first = i;
        last = i;
        changed++;
    }
    if (!changed) {
        free(before); free(after);
        snprintf(error, error_capacity, "the patch changes nothing");
        return -1;
    }
    patch->before = before; patch->after = after; patch->size = size;
    patch->changed = changed; patch->first = first; patch->last = last;
    return 0;
}

size_t oracles_graphics_patch_put(const OraclesGraphicsPatch *patch, uint8_t *image, size_t image_size, size_t *kept)
{
    size_t put = 0, left = 0;
    if (patch->before && patch->after && image) {
        const size_t size = patch->size < image_size ? patch->size : image_size;
        for (size_t i = patch->first; i <= patch->last && i < size; i++) {
            if (patch->before[i] == patch->after[i]) continue;
            if (image[i] == patch->before[i]) { image[i] = patch->after[i]; put++; }
            else if (image[i] != patch->after[i]) left++;
        }
        for (size_t i = size; i <= patch->last && i < patch->size; i++) if (patch->before[i] != patch->after[i]) left++;
    }
    if (kept) *kept = left;
    return put;
}

void oracles_graphics_patch_free(OraclesGraphicsPatch *patch)
{
    free(patch->before);
    free(patch->after);
    memset(patch, 0, sizeof *patch);
}
