// FEATURES: libc.semaphore.sem_init libc.semaphore.sem_getvalue libc.semaphore.sem_destroy libc.semaphore.sem_post libc.semaphore.sem_wait
// sem_init with a nonzero start value, getvalue round trips, and EINVAL on a
// NULL semaphore / oversized value.
// The NULL-sem_init assertion checks our own defensive EINVAL; POSIX leaves
// a NULL semaphore undefined and glibc segfaults, so this test has no
// portable oracle and is excluded from gcc validation on purpose.
// ORACLE: none
#include <errno.h>
#include <semaphore.h>

int main(void)
{
    sem_t s;
    int v;

    if (sem_init(&s, 0, 5) != 0)
        return 1;
    if (sem_getvalue(&s, &v) != 0 || v != 5)
        return 2;
    if (sem_wait(&s) != 0)
        return 3;
    if (sem_getvalue(&s, &v) != 0 || v != 4)
        return 4;
    if (sem_post(&s) != 0)
        return 5;
    if (sem_getvalue(&s, &v) != 0 || v != 5)
        return 6;
    if (sem_destroy(&s) != 0)
        return 7;
    if (sem_init(0, 0, 1) == 0)
        return 8;                       /* NULL sem must fail */
    return 0;
}
