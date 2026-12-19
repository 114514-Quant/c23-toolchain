/* aux/p2rs.h — shared helpers for the tests/c/libc/p2_reentrant_stdio suite
 * (phase 2, ELEC-500, PH2-LIBC-REENTRANT-STDIO).
 *
 * Not a test itself: run_tests.py / lint_tests.py / validate_tests.py skip aux/
 * directories.  Each test includes this with `#include "aux/p2rs.h"` and
 * provides its own main().
 *
 * House style: tests are self-checking and print nothing; a failing check
 * returns a distinctive nonzero exit status from main (or from a worker body
 * into its slot).
 */
#ifndef P2RS_AUX_H
#define P2RS_AUX_H

#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <stddef.h>
#include <string.h>
#include <time.h>

/* Fails the enclosing function (main or a worker body) with the given code. */
#define P2RS_CHECK(cond, code) do { if (!(cond)) return (code); } while (0)

/* Encode worker i's error e as a main() exit status unique per (worker, check). */
#define P2RS_ENC(i, e) (1000 * ((i) + 1) + (e))

typedef struct { int idx; int err; } p2rs_slot_t;

/* Spawn n workers; worker i gets arg = &slots[i] with idx = i, err = 0.
 * Returns 0, or 800000+i when pthread_create for worker i failed. */
static int p2rs_spawn(pthread_t *t, void *(*fn)(void *), p2rs_slot_t *slots, int n)
{
    for (int i = 0; i < n; i++) {
        slots[i].idx = i;
        slots[i].err = 0;
    }
    for (int i = 0; i < n; i++) {
        if (pthread_create(&t[i], 0, fn, &slots[i]) != 0) {
            for (int j = 0; j < i; j++) {
                slots[j].err = 799000;      /* not spawned; body never ran */
                pthread_join(t[j], 0);
            }
            return 800000 + i;
        }
    }
    return 0;
}

/* Join n workers; return 0, or the first failing worker's encoded error. */
static int p2rs_join(pthread_t *t, p2rs_slot_t *slots, int n)
{
    for (int i = 0; i < n; i++) {
        if (pthread_join(t[i], 0) != 0)
            return 900000 + i;
        if (slots[i].err != 0)
            return P2RS_ENC(i, slots[i].err);
    }
    return 0;
}

/* Sleep for about ms milliseconds (cond timedwait, no signals). */
static void p2rs_sleep_ms(int ms)
{
    struct timespec dl;
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t c = PTHREAD_COND_INITIALIZER;
    clock_gettime(CLOCK_REALTIME, &dl);
    dl.tv_sec += ms / 1000;
    dl.tv_nsec += (ms % 1000) * 1000000L;
    if (dl.tv_nsec >= 1000000000L) {
        dl.tv_nsec -= 1000000000L;
        dl.tv_sec += 1;
    }
    pthread_mutex_lock(&m);
    pthread_cond_timedwait(&c, &m, &dl);
    pthread_mutex_unlock(&m);
}

#endif /* P2RS_AUX_H */
