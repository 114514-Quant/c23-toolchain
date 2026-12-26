// FEATURES: libc.pthread.pthread_cond_wait libc.pthread.pthread_cond_signal libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// Ping-pong: two threads strictly alternate turns using one mutex and two
// condition variables; neither runs ahead of the other.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include "aux/p2t.h"

#define ROUNDS 500

static pthread_mutex_t g_m;
static pthread_cond_t g_cv_a, g_cv_b;
static int g_turn;                    /* 0: A's turn, 1: B's turn */
static int g_a_count, g_b_count;

static void *player_a(void *arg)
{
    p2t_slot_t *s = arg;
    for (int i = 0; i < ROUNDS; i++) {
        pthread_mutex_lock(&g_m);
        while (g_turn != 0)
            pthread_cond_wait(&g_cv_a, &g_m);
        g_a_count++;
        g_turn = 1;
        pthread_cond_signal(&g_cv_b);
        pthread_mutex_unlock(&g_m);
    }
    return 0;
}

static void *player_b(void *arg)
{
    p2t_slot_t *s = arg;
    for (int i = 0; i < ROUNDS; i++) {
        pthread_mutex_lock(&g_m);
        while (g_turn != 1)
            pthread_cond_wait(&g_cv_b, &g_m);
        g_b_count++;
        g_turn = 0;
        pthread_cond_signal(&g_cv_a);
        pthread_mutex_unlock(&g_m);
    }
    return 0;
}

int main(void)
{
    pthread_t a, b;
    p2t_slot_t sa = { 0, 0 }, sb = { 0, 0 };

    if (pthread_mutex_init(&g_m, 0) != 0) return 1;
    if (pthread_cond_init(&g_cv_a, 0) != 0) return 2;
    if (pthread_cond_init(&g_cv_b, 0) != 0) return 3;
    if (pthread_create(&b, 0, player_b, &sb) != 0) return 4;
    if (pthread_create(&a, 0, player_a, &sa) != 0) return 5;
    pthread_join(a, 0);
    pthread_join(b, 0);
    if (sa.err || sb.err) return 6;
    if (g_a_count != ROUNDS || g_b_count != ROUNDS) return 7;
    return 0;
}
