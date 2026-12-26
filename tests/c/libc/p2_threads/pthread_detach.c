// FEATURES: libc.pthread.pthread_detach libc.pthread.pthread_create libc.pthread.pthread_attr_init libc.pthread.pthread_attr_setdetachstate libc.pthread.pthread_attr_getdetachstate libc.pthread.pthread_attr_destroy
// ORACLE: any
// TIMEOUT: 20
// A detached thread must run to completion without being joined; the main
// thread observes the work through a mutex+cond gate.
#include <pthread.h>
#include "aux/p2t.h"

static p2t_gate_t g_gate;
static pthread_mutex_t g_m;
static int g_counter;

/* Each detached worker signals completion through the gate it is handed,
 * not a shared one: two detached threads must not open the same gate. */
typedef struct {
    p2t_slot_t slot;
    p2t_gate_t *gate;
} p2t_job_t;

static void *detached_worker(void *arg)
{
    p2t_job_t *j = arg;
    p2t_slot_t *s = &j->slot;
    for (int i = 0; i < 100; i++) {
        if (pthread_mutex_lock(&g_m) != 0) { s->err = 1; break; }
        g_counter++;
        pthread_mutex_unlock(&g_m);
    }
    p2t_gate_open(j->gate);
    return 0;
}

int main(void)
{
    pthread_t t;
    p2t_job_t j1 = { { 0, 0 }, &g_gate };

    P2T_CHECK(pthread_mutex_init(&g_m, 0) == 0, 1);
    P2T_CHECK(p2t_gate_init(&g_gate) == 0, 2);

    /* detached after creation */
    P2T_CHECK(pthread_create(&t, 0, detached_worker, &j1) == 0, 3);
    P2T_CHECK(pthread_detach(t) == 0, 4);
    P2T_CHECK(p2t_gate_wait(&g_gate, 15000) == 0, 5);
    P2T_CHECK(j1.slot.err == 0, 6 + j1.slot.err);
    P2T_CHECK(g_counter == 100, 7);

    /* detached at creation via the attr */
    p2t_gate_t g2;
    P2T_CHECK(p2t_gate_init(&g2) == 0, 8);
    pthread_attr_t a;
    P2T_CHECK(pthread_attr_init(&a) == 0, 9);
    P2T_CHECK(pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED) == 0, 10);
    int st = -1;
    P2T_CHECK(pthread_attr_getdetachstate(&a, &st) == 0 && st == PTHREAD_CREATE_DETACHED, 11);
    p2t_job_t j2 = { { 0, 0 }, &g2 };
    P2T_CHECK(pthread_create(&t, &a, detached_worker, &j2) == 0, 12);
    P2T_CHECK(pthread_attr_destroy(&a) == 0, 13);
    P2T_CHECK(p2t_gate_wait(&g2, 15000) == 0, 14);
    P2T_CHECK(j2.slot.err == 0, 15 + j2.slot.err);
    P2T_CHECK(g_counter == 200, 16);
    return 0;
}
