/* aux/p2t.h — shared helpers for the tests/c/libc/p2_threads suite (phase 2, ELEC-500).
 *
 * Not a test itself: run_tests.py / lint_tests.py / validate_tests.py skip aux/ directories.
 * Each test includes this with `#include "aux/p2t.h"` and provides its own main().
 *
 * House style: tests are self-checking and print nothing; a failing check returns a
 * distinctive nonzero exit status from main (or from a worker body into its slot).
 */
#ifndef P2T_AUX_H
#define P2T_AUX_H

#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>
#include <time.h>

/* ---- self-check helpers ------------------------------------------------ */

/* Fails the enclosing function (main or a worker body) with the given code. */
#define P2T_CHECK(cond, code) do { if (!(cond)) return (code); } while (0)

/* Encode worker i's error e as a main() exit status unique per (worker, check). */
#define P2T_ENC(i, e) (1000 * ((i) + 1) + (e))

typedef struct { int idx; int err; } p2t_slot_t;

/* Spawn n workers; worker i gets arg = &slots[i] with idx = i, err = 0.
 * Returns 0, or 800000+i when pthread_create for worker i failed. */
static int p2t_spawn(pthread_t *t, void *(*fn)(void *), p2t_slot_t *slots, int n)
{
    for (int i = 0; i < n; i++) {
        slots[i].idx = i;
        slots[i].err = 0;
    }
    for (int i = 0; i < n; i++)
        if (pthread_create(&t[i], 0, fn, &slots[i]) != 0) {
            for (int j = 0; j < i; j++) {
                slots[j].err = 799000;      /* not spawned; body never ran */
                pthread_join(t[j], 0);
            }
            return 800000 + i;
        }
    return 0;
}

/* Join n workers; return 0, or the first failing worker's encoded error. */
static int p2t_join(pthread_t *t, p2t_slot_t *slots, int n)
{
    for (int i = 0; i < n; i++) {
        if (pthread_join(t[i], 0) != 0)
            return 900000 + i;
        if (slots[i].err != 0)
            return P2T_ENC(i, slots[i].err);
    }
    return 0;
}

/* Absolute deadline `ms` milliseconds from now, on CLOCK_REALTIME. */
static struct timespec p2t_deadline_ms(long ms)
{
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    t.tv_sec += ms / 1000;
    t.tv_nsec += (ms % 1000) * 1000000L;
    if (t.tv_nsec >= 1000000000L) {
        t.tv_nsec -= 1000000000L;
        t.tv_sec += 1;
    }
    return t;
}

/* Whole milliseconds from `from` to `to` (both TIME_UTC timespecs). */
static long p2t_elapsed_ms(const struct timespec *from, const struct timespec *to)
{
    long ms = (to->tv_sec - from->tv_sec) * 1000L;
    ms += (to->tv_nsec - from->tv_nsec) / 1000000L;
    return ms;
}

/* ---- one-shot "worker finished" gate (mutex + cond, no data races) ----- */

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t c;
    int done;
} p2t_gate_t;

static int p2t_gate_init(p2t_gate_t *g)
{
    g->done = 0;
    if (pthread_mutex_init(&g->m, 0) != 0)
        return 1;
    if (pthread_cond_init(&g->c, 0) != 0) {
        pthread_mutex_destroy(&g->m);
        return 2;
    }
    return 0;
}

static void p2t_gate_destroy(p2t_gate_t *g)
{
    pthread_cond_destroy(&g->c);
    pthread_mutex_destroy(&g->m);
}

static void p2t_gate_open(p2t_gate_t *g)
{
    pthread_mutex_lock(&g->m);
    g->done = 1;
    pthread_cond_broadcast(&g->c);
    pthread_mutex_unlock(&g->m);
}

/* Block until the gate is opened; 0 when opened, the cond error otherwise
 * (e.g. ETIMEDOUT after `ms` milliseconds). */
static int p2t_gate_wait(p2t_gate_t *g, long ms)
{
    struct timespec dl = p2t_deadline_ms(ms);
    int rc = 0;
    pthread_mutex_lock(&g->m);
    while (!g->done && rc == 0)
        rc = pthread_cond_timedwait(&g->c, &g->m, &dl);
    pthread_mutex_unlock(&g->m);
    return g->done ? 0 : (rc != 0 ? rc : 1);
}

/* Non-blocking check whether the gate has been opened. */
static int p2t_gate_opened(p2t_gate_t *g)
{
    int d;
    pthread_mutex_lock(&g->m);
    d = g->done;
    pthread_mutex_unlock(&g->m);
    return d;
}

/* Sleep for about ms milliseconds. */
static void p2t_sleep_ms(int ms)
{
    struct timespec dl = p2t_deadline_ms(ms);
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t c = PTHREAD_COND_INITIALIZER;
    pthread_mutex_lock(&m);
    pthread_cond_timedwait(&c, &m, &dl);
    pthread_mutex_unlock(&m);
}

/* ---- round rendezvous: main releases n parked children round by round -- */

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t c;
    int waiting;    /* children currently parked in cond_wait */
    int go;         /* highest round released so far (rounds start at 1) */
} p2t_rounds_t;

static int p2t_rounds_init(p2t_rounds_t *r)
{
    r->waiting = 0;
    r->go = 0;
    if (pthread_mutex_init(&r->m, 0) != 0)
        return -1;
    if (pthread_cond_init(&r->c, 0) != 0) {
        pthread_mutex_destroy(&r->m);
        return -2;
    }
    return 0;
}

static void p2t_rounds_destroy(p2t_rounds_t *r)
{
    pthread_cond_destroy(&r->c);
    pthread_mutex_destroy(&r->m);
}

/* Child side: park until main releases round `round` (rounds start at 1). */
static void p2t_rounds_wait(p2t_rounds_t *r, int round)
{
    pthread_mutex_lock(&r->m);
    r->waiting++;
    while (r->go < round)
        pthread_cond_wait(&r->c, &r->m);
    r->waiting--;
    pthread_mutex_unlock(&r->m);
}

/* Main side: release round `round` once all n children are parked. */
static void p2t_rounds_release(p2t_rounds_t *r, int n, int round)
{
    pthread_mutex_lock(&r->m);
    while (r->waiting < n) {
        pthread_mutex_unlock(&r->m);
        sched_yield();
        pthread_mutex_lock(&r->m);
    }
    r->go = round;
    pthread_cond_broadcast(&r->c);
    pthread_mutex_unlock(&r->m);
}

#endif /* P2T_AUX_H */
