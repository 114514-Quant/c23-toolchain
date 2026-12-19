/* <semaphore.h> — POSIX unnamed semaphores (phase 2, ELEC-500). LOCKED specification header.
 * sem_t is opaque (all-zero = value 0). Implemented by task PH2-PTHREAD-SYNC. */
#ifndef _C23_SEMAPHORE_H
#define _C23_SEMAPHORE_H
#include <time.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { int __i[8]; } sem_t;
#define SEM_FAILED ((sem_t *)0)
int sem_init(sem_t *sem, int pshared, unsigned int value);
int sem_destroy(sem_t *sem);
int sem_wait(sem_t *sem);
int sem_trywait(sem_t *sem);
int sem_timedwait(sem_t *restrict sem, const struct timespec *restrict abstime);
int sem_post(sem_t *sem);
int sem_getvalue(sem_t *restrict sem, int *restrict sval);
#ifdef __cplusplus
}
#endif
#endif
