#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.pthread.pthread_rwlock_tryrdlock libc.pthread.pthread_rwlock_trywrlock libc.pthread.pthread_rwlock_rdlock libc.pthread.pthread_rwlock_wrlock libc.pthread.pthread_rwlock_unlock
// trylock semantics: tryrd and trywr succeed on a free lock, fail with EBUSY
// while the other mode is held (tryrd reports EBUSY even when the caller
// itself holds the write lock), and succeed again after unlock.
// ORACLE: any
// TIMEOUT: 20
#include <errno.h>
#include <pthread.h>

int main(void)
{
    pthread_rwlock_t rw;
    if (pthread_rwlock_init(&rw, 0) != 0) return 1;

    if (pthread_rwlock_tryrdlock(&rw) != 0) return 2;       /* free -> reader */
    if (pthread_rwlock_tryrdlock(&rw) != 0) return 3;       /* second reader ok */
    if (pthread_rwlock_trywrlock(&rw) != EBUSY) return 4;   /* readers hold */
    if (pthread_rwlock_unlock(&rw) != 0) return 5;
    if (pthread_rwlock_unlock(&rw) != 0) return 6;

    if (pthread_rwlock_trywrlock(&rw) != 0) return 7;       /* free -> writer */
    if (pthread_rwlock_trywrlock(&rw) != EBUSY) return 8;   /* writer holds */
    if (pthread_rwlock_tryrdlock(&rw) != EBUSY) return 9;   /* writer holds */
    if (pthread_rwlock_unlock(&rw) != 0) return 10;

    if (pthread_rwlock_destroy(&rw) != 0) return 11;
    return 0;
}
