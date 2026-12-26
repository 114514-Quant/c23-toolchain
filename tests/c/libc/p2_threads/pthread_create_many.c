// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
// 16 threads, each with its own argument struct; the heap-allocated return
// value must arrive intact and be freed by the joiner.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include "aux/p2t.h"

#define N 16

typedef struct { int idx; long sum; } job_t;

static void *worker(void *arg)
{
    job_t *j = arg;
    long *out = malloc(sizeof *out);
    if (!out)
        return 0;
    for (int i = 0; i <= j->idx; i++)
        j->sum += i;
    *out = j->sum;
    return out;
}

int main(void)
{
    job_t jobs[N];
    pthread_t t[N];

    for (int i = 0; i < N; i++) {
        jobs[i].idx = i;
        jobs[i].sum = 0;
    }
    for (int i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, worker, &jobs[i]) != 0)
            return 800000 + i;
    for (int i = 0; i < N; i++) {
        void *ret = 0;
        if (pthread_join(t[i], &ret) != 0)
            return 900000 + i;
        if (ret == 0)
            return 950000 + i;
        long got = *(long *)ret;
        free(ret);
        if (got != (long)i * (i + 1) / 2)
            return 700000 + i;
    }
    return 0;
}
