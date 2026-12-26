// FEATURES: libc.semaphore.sem_init libc.semaphore.sem_trywait libc.semaphore.sem_post libc.semaphore.sem_getvalue libc.semaphore.sem_destroy
// trywait on an empty semaphore fails with EAGAIN; after a post it succeeds;
// getvalue tracks the count through the sequence.
// ORACLE: any
#include <errno.h>
#include <semaphore.h>

int main(void)
{
    sem_t s;
    int v;

    if (sem_init(&s, 0, 0) != 0)
        return 1;
    if (sem_trywait(&s) == 0)
        return 2;                       /* must fail on zero */
    if (errno != EAGAIN)
        return 3;
    if (sem_getvalue(&s, &v) != 0 || v != 0)
        return 4;
    if (sem_post(&s) != 0)
        return 5;
    if (sem_getvalue(&s, &v) != 0 || v != 1)
        return 6;
    if (sem_trywait(&s) != 0)
        return 7;                       /* must succeed now */
    if (sem_getvalue(&s, &v) != 0 || v != 0)
        return 8;
    if (sem_destroy(&s) != 0)
        return 9;
    return 0;
}
