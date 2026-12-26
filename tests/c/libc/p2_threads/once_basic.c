// FEATURES: libc.pthread.pthread_once libc.pthread.PTHREAD_ONCE_INIT
// pthread_once runs the routine exactly once even when many threads race to
// it, and later calls see the routine's effects.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include "aux/p2t.h"

static pthread_once_t g_once = PTHREAD_ONCE_INIT;
static p2t_gate_t g_done;
static int g_calls;
static int g_seen;

static void init_routine(void)
{
    g_calls++;
    g_seen = 42;
    p2t_sleep_ms(20);            /* widen the race window */
}

static void *racer(void *arg)
{
    p2t_slot_t *s = arg;
    pthread_once(&g_once, init_routine);
    if (g_calls != 1) s->err = 1;
    if (g_seen != 42 && s->err == 0) s->err = 2;
    p2t_gate_open(&g_done);
    return 0;
}

int main(void)
{
    pthread_t t[6];
    p2t_slot_t slots[6] = {0};

    if (p2t_gate_init(&g_done) != 0) return 1;
    int rc = p2t_spawn(t, racer, slots, 6);
    if (rc == 0)
        rc = p2t_join(t, slots, 6);
    if (rc != 0) return rc;
    if (g_calls != 1) return 2;
    return 0;
}
