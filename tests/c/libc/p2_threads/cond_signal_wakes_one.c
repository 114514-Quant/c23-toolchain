// FEATURES: libc.pthread.pthread_cond_signal libc.pthread.pthread_cond_wait libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock libc.sched.sched_yield
// Two waiters parked on one condition: two signals wake both of them.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include <stdint.h>
#include <sched.h>

static pthread_mutex_t g_m;
static pthread_cond_t g_c;
static int g_parked[2], g_wake[2], g_err[2];

static void *waiter(void *arg)
{
    int me = (int)(intptr_t)arg;
    if (pthread_mutex_lock(&g_m) != 0) { g_err[me] = 1; return 0; }
    g_parked[me] = 1;                        /* main may signal once it sees this */
    while (!g_wake[me])
        if (pthread_cond_wait(&g_c, &g_m) != 0) { g_err[me] = 2; break; }
    pthread_mutex_unlock(&g_m);
    return 0;
}

int main(void)
{
    pthread_t t[2];

    if (pthread_mutex_init(&g_m, 0) != 0) return 1;
    if (pthread_cond_init(&g_c, 0) != 0) return 2;
    for (int i = 0; i < 2; i++)
        if (pthread_create(&t[i], 0, waiter, (void *)(intptr_t)i) != 0)
            return 3;
    for (;;) {
        int ready;
        pthread_mutex_lock(&g_m);
        ready = g_parked[0] && g_parked[1];
        pthread_mutex_unlock(&g_m);
        if (ready) break;
        sched_yield();
    }
    pthread_mutex_lock(&g_m);
    g_wake[0] = 1;
    g_wake[1] = 1;
    pthread_mutex_unlock(&g_m);
    pthread_cond_signal(&g_c);
    pthread_cond_signal(&g_c);
    for (int i = 0; i < 2; i++)
        pthread_join(t[i], 0);
    if (g_err[0] || g_err[1]) return 5;
    return 0;
}
