// FEATURES: libc.pthread.pthread_mutex_init libc.pthread.pthread_mutex_trylock libc.pthread.pthread_mutex_unlock
// trylock succeeds on a free mutex, fails with EBUSY while it is held (from
// the same thread), and succeeds again after unlock.
// ORACLE: any
// TIMEOUT: 20
#include <errno.h>
#include <pthread.h>

int main(void)
{
    pthread_mutex_t m;
    if (pthread_mutex_init(&m, 0) != 0) return 1;
    if (pthread_mutex_trylock(&m) != 0) return 2;
    if (pthread_mutex_trylock(&m) != EBUSY) return 3;
    if (pthread_mutex_unlock(&m) != 0) return 4;
    if (pthread_mutex_trylock(&m) != 0) return 5;
    if (pthread_mutex_unlock(&m) != 0) return 6;
    if (pthread_mutex_destroy(&m) != 0) return 7;
    return 0;
}
