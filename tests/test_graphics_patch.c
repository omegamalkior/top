/* A graphics patch over an original ROM (graphics_patch.h): read against the ROM it is made for, put into a composed
 * image where that image still has the original's bytes, refused for another ROM. */
#include "bps.h"
#include "graphics_patch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); failures++; } } while (0)

static size_t put_number(uint8_t *out, uint64_t data)
{
    size_t n = 0;
    for (;;) {
        const uint8_t x = data & 0x7f;
        data >>= 7;
        if (!data) { out[n++] = 0x80 | x; break; }
        out[n++] = x;
        data--;
    }
    return n;
}

static void put32(uint8_t *out, uint32_t v) { out[0] = (uint8_t)v; out[1] = (uint8_t)(v >> 8); out[2] = (uint8_t)(v >> 16); out[3] = (uint8_t)(v >> 24); }

/* A BPS patch from `source` to `target`, of one size: a SourceRead for each run the two share, a TargetRead for each
 * run that differs. */
static size_t make_patch(const uint8_t *source, const uint8_t *target, size_t size, uint8_t *out)
{
    size_t n = 0;
    memcpy(out, "BPS1", 4); n = 4;
    n += put_number(out + n, size);
    n += put_number(out + n, size);
    n += put_number(out + n, 0);
    for (size_t i = 0; i < size;) {
        const int same = source[i] == target[i];
        size_t j = i;
        while (j < size && (source[j] == target[j]) == same) j++;
        n += put_number(out + n, ((uint64_t)(j - i - 1) << 2) | (same ? 0u : 1u));
        if (!same) { memcpy(out + n, target + i, j - i); n += j - i; }
        i = j;
    }
    put32(out + n, oracles_crc32(source, size)); n += 4;
    put32(out + n, oracles_crc32(target, size)); n += 4;
    put32(out + n, oracles_crc32(out, n)); n += 4;
    return n;
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: test_graphics_patch TMP\n"); return 2; }
    enum { SIZE = 4096 };
    static uint8_t rom[SIZE], redrawn[SIZE], composed[SIZE], file[SIZE * 2];
    for (unsigned i = 0; i < SIZE; i++) rom[i] = (uint8_t)(i * 7u + (i >> 5));
    memcpy(redrawn, rom, SIZE);
    for (unsigned i = 1000; i < 1100; i++) redrawn[i] = (uint8_t)~rom[i];   /* the sprites */
    for (unsigned i = 2000; i < 2010; i++) redrawn[i] = (uint8_t)(rom[i] + 1u);
    const size_t patch_size = make_patch(rom, redrawn, SIZE, file);
    FILE *f = fopen(argv[1], "wb");
    CHECK(f && fwrite(file, 1, patch_size, f) == patch_size);
    if (f) fclose(f);

    char error[256] = "";
    OraclesGraphicsPatch patch;
    CHECK(oracles_graphics_patch_read(&patch, argv[1], rom, SIZE, error, sizeof error) == 0);
    CHECK(patch.changed == 110u && patch.first == 1000u && patch.last == 2009u && patch.size == SIZE);

    /* The image as read: the patch whole. */
    memcpy(composed, rom, SIZE);
    size_t kept = 99;
    CHECK(oracles_graphics_patch_put(&patch, composed, SIZE, &kept) == 110u && kept == 0u);
    CHECK(!memcmp(composed, redrawn, SIZE));
    /* Put again: nothing more to put, nothing kept back. */
    CHECK(oracles_graphics_patch_put(&patch, composed, SIZE, &kept) == 0u && kept == 0u);

    /* An image something else composed (a mod's house, a language): its own bytes stay, the others are put, and
     * nothing outside the patch moves. */
    memcpy(composed, rom, SIZE);
    composed[10] ^= 0xffu;                                            /* outside the patch */
    for (unsigned i = 1050; i < 1060; i++) composed[i] = 0xa5u;       /* inside it */
    CHECK(oracles_graphics_patch_put(&patch, composed, SIZE, &kept) == 100u && kept == 10u);
    CHECK(composed[10] == (uint8_t)(rom[10] ^ 0xffu) && composed[1055] == 0xa5u && composed[1000] == redrawn[1000] && composed[2005] == redrawn[2005]);
    CHECK(!memcmp(composed + 1100, rom + 1100, 900) && !memcmp(composed + 2010, rom + 2010, SIZE - 2010));

    /* A shorter image: what is beyond it is counted as left. */
    memcpy(composed, rom, SIZE);
    CHECK(oracles_graphics_patch_put(&patch, composed, 1500, &kept) == 100u && kept == 10u);
    oracles_graphics_patch_free(&patch);
    CHECK(!patch.before && !patch.after);

    /* Another ROM: refused by the patch's own checksum, nothing kept. */
    memcpy(composed, rom, SIZE);
    composed[5]++;
    CHECK(oracles_graphics_patch_read(&patch, argv[1], composed, SIZE, error, sizeof error) != 0 && error[0] && !patch.before);
    /* No file; a patch that changes nothing. */
    CHECK(oracles_graphics_patch_read(&patch, "no-such-file.bps", rom, SIZE, error, sizeof error) != 0 && !patch.before);
    const size_t same_size = make_patch(rom, rom, SIZE, file);
    f = fopen(argv[1], "wb");
    CHECK(f && fwrite(file, 1, same_size, f) == same_size);
    if (f) fclose(f);
    CHECK(oracles_graphics_patch_read(&patch, argv[1], rom, SIZE, error, sizeof error) != 0 && !patch.before);
    remove(argv[1]);

    if (failures) { fprintf(stderr, "test_graphics_patch: %d failure(s)\n", failures); return 1; }
    printf("test_graphics_patch: ok\n");
    return 0;
}
