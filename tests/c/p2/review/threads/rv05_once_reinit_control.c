// FEATURES: libc.pthread.pthread_once
/* rv05 — control test (expected to pass on both c23cc and glibc): pthread_once
 * runs the init routine exactly once and later calls observe completion without
 * re-running it.  Complements rv04, which covers the concurrent-waiter path.
 */
#include <stdio.h>

typedef int pthread_once_t;
extern int pthread_once(pthread_once_t *, void (*)(void));

static pthread_once_t ctl;
static int init_count;

static void init_fn(void)
{
    init_count++;
}

int main(void)
{
    for (int i = 0; i < 5; i++)
        if (pthread_once(&ctl, init_fn) != 0)
            return 2;
    if (init_count != 1) {
        printf("pthread_once ran init %d times, expected 1\n", init_count);
        return 1;
    }
    return 0;
}
