/* tests/c/libc/p2_atomic/aux/p2a.h — shared helpers for the p2_atomic suite
 * (phase 2, ELEC-500).
 *
 * Not a test itself: run_tests.py / lint_tests.py / validate_tests.py skip aux/
 * directories.  Each test includes this with `#include "aux/p2a.h"` and provides
 * its own main().
 *
 * House style: tests are self-checking and print one "OK <name>" line; a failing
 * check returns a distinctive nonzero exit status from main (or records an error
 * into the worker's slot, which p2a_join turns into a unique exit status).
 */
#ifndef P2A_H
#define P2A_H

#include <pthread.h>
#include <stddef.h>

/* per-worker slot handed to each spawned thread */
typedef struct {
    int idx;   /* worker number, 0..n-1 */
    int err;   /* 0 = ok, else worker-local check number */
} p2a_slot_t;

/* Encode worker i's error e as a main() exit status unique per (worker, check). */
#define P2A_ENC(i, e) (1000 * ((i) + 1) + (e))

/* Spawn n workers; worker i gets arg = &slots[i] with idx = i, err = 0.
 * Returns 0, or 800000+i when pthread_create for worker i failed. */
static int p2a_spawn(pthread_t *t, void *(*fn)(void *), p2a_slot_t *slots, int n)
{
    for (int i = 0; i < n; i++) {
        slots[i].idx = i;
        slots[i].err = 0;
    }
    for (int i = 0; i < n; i++)
        if (pthread_create(&t[i], 0, fn, &slots[i]) != 0)
            return 800000 + i;
    return 0;
}

/* Join n workers; return 0, or the first failing worker's encoded error. */
static int p2a_join(pthread_t *t, p2a_slot_t *slots, int n)
{
    for (int i = 0; i < n; i++) {
        if (pthread_join(t[i], 0) != 0)
            return 900000 + i;
        if (slots[i].err != 0)
            return P2A_ENC(i, slots[i].err);
    }
    return 0;
}

#endif /* P2A_H */
