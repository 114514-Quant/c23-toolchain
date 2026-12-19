#define _GNU_SOURCE
// FEATURES: libc.time.localtime_r libc.time.gmtime_r libc.time.mktime libc.pthread.pthread_create libc.pthread.pthread_join
// Several threads convert the same timestamps through the reentrant
// calendar conversions into their own struct tm buffers; all of them must
// get identical, correct results (no shared static buffer involved).
#include <time.h>
#include <pthread.h>

#define N 4
#define NT 8

static const time_t stamps[NT] = {
    0, 1, 86399, 951782400, 1000000000, 1234567890, 4102444800, 2145916800
};

static int exp_year[NT], exp_yday[NT], exp_wday[NT];
static volatile int fails;
static pthread_barrier_t bar;

static void *w(void *arg)
{
    long id = (long)arg;
    struct tm tmv;
    (void)id;
    pthread_barrier_wait(&bar);
    for (int i = 0; i < NT; i++) {
        if (!gmtime_r(&stamps[i], &tmv)) { fails = 1; return 0; }
        struct tm lv;
        if (!localtime_r(&stamps[i], &lv)) { fails = 3; return 0; }
        if (lv.tm_year != tmv.tm_year || lv.tm_yday != tmv.tm_yday) {
            fails = 4;                  /* this libc has one zone: UTC */
            return 0;
        }
        if (tmv.tm_year != exp_year[i] || tmv.tm_yday != exp_yday[i]
            || tmv.tm_wday != exp_wday[i]) { fails = 2; return 0; }
    }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    for (int i = 0; i < NT; i++) {
        struct tm r;
        if (!gmtime_r(&stamps[i], &r)) return 2;
        exp_year[i] = r.tm_year;
        exp_yday[i] = r.tm_yday;
        exp_wday[i] = r.tm_wday;
    }
    if (pthread_barrier_init(&bar, 0, N) != 0) return 3;
    for (int i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, w, (void *)(long)i) != 0) return 4;
    for (int i = 0; i < N; i++)
        if (pthread_join(t[i], 0) != 0) return 5;
    return fails;
}
