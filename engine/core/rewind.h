/* The history a game rewinds through: the states of its last frames, newest last, kept small.  Only the latest state
 * is kept whole; each earlier one is kept as what differs from the state after it (their XOR, its runs of zeros
 * counted), which between two frames of a game is a few hundred bytes of a state of a hundred thousand.  Stepping back
 * rebuilds the state before the latest in place.  Bounded in states and in bytes: the oldest are let go. */
#ifndef ORACLES_REWIND_H
#define ORACLES_REWIND_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OraclesRewind OraclesRewind;

/* A history of `max_states` states at most and `max_bytes` of differences at most; NULL without memory. */
OraclesRewind *oracles_rewind_start(size_t max_states, size_t max_bytes);
void oracles_rewind_stop(OraclesRewind *rewind);

/* The state of the frame just played, which the history takes (allocated with malloc): 0, or -1 without memory, the
 * state freed and the history emptied. */
int oracles_rewind_push(OraclesRewind *rewind, uint8_t *state, size_t size);

/* One state back: the state before the latest, which becomes the latest; where there is none before it, the latest
 * again, *oldest set.  The history's own bytes, good until the next call; NULL for an empty history. */
const uint8_t *oracles_rewind_back(OraclesRewind *rewind, size_t *size, int *oldest);

/* The states kept (the latest counted), and the bytes they take. */
size_t oracles_rewind_states(const OraclesRewind *rewind);
size_t oracles_rewind_bytes(const OraclesRewind *rewind);
void oracles_rewind_clear(OraclesRewind *rewind);

#ifdef __cplusplus
}
#endif

#endif
