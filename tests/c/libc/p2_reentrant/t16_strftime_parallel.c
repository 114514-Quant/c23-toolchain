#define _GNU_SOURCE
// FEATURES: libc.time.strftime libc.pthread.pthread_create libc.pthread.pthread_join
// strftime() uses no shared state: threads formatting the same struct tm
// into their own buffers must all produce the identical C-locale string.
#include <time.h>
#include <string.h>
#include <pthread.h>

#define N 4

static struct tm sample;
static const char *fmt = "%Y-%m-%d %H:%M:%S";
static volatile int fails;

static void *w(void *arg)
{
    long id = (long)arg;
    char out[64];
    (void)id;
    size_t n = strftime(out, sizeof out, fmt, &sample);
    if (n != 19 || strcmp(out, "2031-05-15 12:34:56") != 0)
        fails = 1;
    return 0;
}

int main(void)
{
    pthread_t t[N];
    memset(&sample, 0, sizeof sample);
    sample.tm_year = 2031 - 1900;
    sample.tm_mon = 4;            /* May */
    sample.tm_mday = 15;
    sample.tm_hour = 12;
    sample.tm_min = 34;
    sample.tm_sec = 56;
    for (int i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, w, (void *)(long)i) != 0) return 2;
    for (int i = 0; i < N; i++)
        if (pthread_join(t[i], 0) != 0) return 3;
    return fails;
}
