// FEATURES: libc.pthread.pthread_key_create libc.pthread.pthread_key_delete libc.pthread.pthread_getspecific libc.pthread.pthread_setspecific
// TSD destructor: the destructor runs at thread exit with the thread's last
// value, and can be re-armed a bounded number of times.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include <stdio.h>
#include "aux/p2t.h"

static pthread_key_t g_key;
static p2t_gate_t g_dtor1, g_dtor2;

static void dtor(void *p)
{
    static int calls;
    calls++;
    if (calls == 1) {
        pthread_setspecific(g_key, (void *)(intptr_t)2);   /* re-arm once */
        p2t_gate_open(&g_dtor1);
    } else {
        p2t_gate_open(&g_dtor2);
    }
}

static void *worker(void *arg)
{
    (void)arg;
    pthread_setspecific(g_key, (void *)(intptr_t)1);
    return 0;                       /* exit: dtor(1) -> dtor(2) */
}

int main(void)
{
    pthread_t t;

    if (pthread_key_create(&g_key, dtor) != 0) return 1;
    if (p2t_gate_init(&g_dtor1) != 0) return 2;
    if (p2t_gate_init(&g_dtor2) != 0) return 3;
    if (pthread_create(&t, 0, worker, 0) != 0) return 4;
    if (p2t_gate_wait(&g_dtor1, 15000) != 0) return 5;
    if (p2t_gate_wait(&g_dtor2, 15000) != 0) return 6;
    if (pthread_join(t, 0) != 0) return 7;
    if (pthread_key_delete(g_key) != 0) return 8;
    puts("OK dtor ran twice");
    return 0;
}
