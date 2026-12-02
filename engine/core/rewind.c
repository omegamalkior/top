#include "rewind.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t *bytes;   /* the state before, as its difference from the state after, or whole */
    size_t size;      /* of bytes */
    size_t state;     /* the state's own size */
    int whole;        /* not a difference: the two states were not of one size */
} entry;

struct OraclesRewind {
    uint8_t *latest;
    size_t latest_size;
    entry *entries;        /* a ring: the oldest at first, count of them */
    size_t capacity, first, count;
    size_t bytes, max_bytes;
    uint8_t *scratch;      /* a difference being written */
    size_t scratch_size;
};

OraclesRewind *oracles_rewind_start(size_t max_states, size_t max_bytes)
{
    OraclesRewind *r = calloc(1, sizeof *r);
    if (!r) return NULL;
    r->capacity = max_states > 1 ? max_states - 1 : 1;
    r->entries = calloc(r->capacity, sizeof *r->entries);
    r->max_bytes = max_bytes;
    if (!r->entries) { free(r); return NULL; }
    return r;
}

static void drop_oldest(OraclesRewind *r)
{
    entry *e = &r->entries[r->first];
    r->bytes -= e->size;
    free(e->bytes);
    memset(e, 0, sizeof *e);
    r->first = (r->first + 1) % r->capacity;
    r->count--;
}

void oracles_rewind_clear(OraclesRewind *r)
{
    if (!r) return;
    while (r->count) drop_oldest(r);
    free(r->latest);
    r->latest = NULL;
    r->latest_size = 0;
    r->first = 0;
}

void oracles_rewind_stop(OraclesRewind *r)
{
    if (!r) return;
    oracles_rewind_clear(r);
    free(r->entries);
    free(r->scratch);
    free(r);
}

static size_t put_count(uint8_t *out, size_t value)
{
    size_t n = 0;
    while (value >= 0x80u) { out[n++] = (uint8_t)(value | 0x80u); value >>= 7; }
    out[n++] = (uint8_t)value;
    return n;
}

static size_t get_count(const uint8_t *in, size_t size, size_t *at)
{
    size_t value = 0;
    unsigned shift = 0;
    while (*at < size) {
        const uint8_t b = in[(*at)++];
        value |= (size_t)(b & 0x7fu) << shift;
        if (!(b & 0x80u)) break;
        shift += 7;
    }
    return value;
}

/* The difference of two states of one size: runs of bytes that are the same, counted, between runs that differ, given
 * as their XOR.  At most size + size / 4 + 32 bytes. */
static size_t difference(const uint8_t *before, const uint8_t *after, size_t size, uint8_t *out)
{
    size_t n = 0, i = 0;
    while (i < size) {
        size_t same = 0;
        while (i + same < size && before[i + same] == after[i + same]) same++;
        i += same;
        /* The run that differs, up to the next eight bytes the same: a shorter gap costs more to count than to carry. */
        size_t differ = 0, run = 0;
        while (i + differ < size) {
            if (before[i + differ] == after[i + differ]) { if (++run >= 8) { differ -= run - 1; break; } }
            else run = 0;
            differ++;
        }
        if (i + differ >= size && run) differ -= run < differ ? run : 0;   /* the same bytes at the very end */
        n += put_count(out + n, same);
        n += put_count(out + n, differ);
        for (size_t k = 0; k < differ; k++) out[n++] = (uint8_t)(before[i + k] ^ after[i + k]);
        i += differ;
        if (!same && !differ) break;
    }
    return n;
}

/* Makes `state`, the state after, the state before. */
static void apply(uint8_t *state, size_t size, const uint8_t *in, size_t in_size)
{
    size_t at = 0, i = 0;
    while (at < in_size && i < size) {
        i += get_count(in, in_size, &at);
        size_t differ = get_count(in, in_size, &at);
        for (; differ && i < size && at < in_size; differ--) state[i++] ^= in[at++];
    }
}

int oracles_rewind_push(OraclesRewind *r, uint8_t *state, size_t size)
{
    if (!r || !state) { free(state); return -1; }
    if (r->latest) {
        entry e = { NULL, 0, r->latest_size, 0 };
        if (r->latest_size == size) {
            const size_t worst = size + size / 4 + 32;
            if (r->scratch_size < worst) {
                uint8_t *grown = realloc(r->scratch, worst);
                if (!grown) { free(state); oracles_rewind_clear(r); return -1; }
                r->scratch = grown;
                r->scratch_size = worst;
            }
            e.size = difference(r->latest, state, size, r->scratch);
            e.bytes = malloc(e.size ? e.size : 1);
            if (!e.bytes) { free(state); oracles_rewind_clear(r); return -1; }
            memcpy(e.bytes, r->scratch, e.size);
            free(r->latest);
        } else {
            e.bytes = r->latest;   /* another size: kept whole */
            e.size = r->latest_size;
            e.whole = 1;
        }
        r->latest = NULL;
        if (r->count == r->capacity) drop_oldest(r);
        r->entries[(r->first + r->count) % r->capacity] = e;
        r->count++;
        r->bytes += e.size;
        while (r->count > 1 && r->max_bytes && r->bytes > r->max_bytes) drop_oldest(r);
    }
    r->latest = state;
    r->latest_size = size;
    return 0;
}

const uint8_t *oracles_rewind_back(OraclesRewind *r, size_t *size, int *oldest)
{
    if (oldest) *oldest = 0;
    if (!r || !r->latest) { if (size) *size = 0; return NULL; }
    if (!r->count) { if (oldest) *oldest = 1; if (size) *size = r->latest_size; return r->latest; }
    entry *e = &r->entries[(r->first + r->count - 1) % r->capacity];
    if (e->whole) {
        free(r->latest);
        r->latest = e->bytes;
        r->latest_size = e->state;
    } else {
        apply(r->latest, r->latest_size, e->bytes, e->size);
        free(e->bytes);
    }
    r->bytes -= e->size;
    memset(e, 0, sizeof *e);
    r->count--;
    if (size) *size = r->latest_size;
    return r->latest;
}

size_t oracles_rewind_states(const OraclesRewind *r) { return r && r->latest ? r->count + 1 : 0; }
size_t oracles_rewind_bytes(const OraclesRewind *r) { return r ? r->bytes + r->latest_size : 0; }
