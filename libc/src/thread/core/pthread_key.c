/* pthread_key.c — thread-specific data keys (PH2-PTHREAD-CORE).
 *
 * A fixed key table shared by all threads: each slot holds the registered
 * destructor and an in-use flag. The table is protected by a futex-based
 * lock built on the atomic primitives (atomic.h) — the compiler-atomic
 * mutexes of PH2-PTHREAD-SYNC do not exist yet.
 *
 * Per-thread values live in the TCB (tcb->tsd), so pthread_getspecific /
 * setspecific need no locking at all. Destructors are run by pthread_exit()
 * (pthread_create.c), which reads the destructor pointers without the lock:
 * pthread_key_delete() concurrent with a thread's exit does not run (and
 * does not have to run) that key's destructor.
 */
#include <pthread.h>
#include <errno.h>
#include "../../internal/atomic.h"
#include "../../internal/thread.h"
#include "pthread_impl.h"

struct key_slot {
	void (*dtor)(void *);
	int used;
};

static struct key_slot keytab[PTHREAD_KEYS_MAX];
static volatile int key_lock;

/* Simple futex lock: 0 = unlocked, 1 = locked. */
static void key_lock_get(void)
{
	while (__a_swap(&key_lock, 1))
		__futex_wait(&key_lock, 1, 0);
}

static void key_lock_put(void)
{
	__a_store(&key_lock, 0);
	__futex_wake(&key_lock, 1);
}

int pthread_key_create(pthread_key_t *key, void (*destructor)(void *))
{
	key_lock_get();
	for (int i = 0; i < PTHREAD_KEYS_MAX; i++) {
		if (!keytab[i].used) {
			keytab[i].used = 1;
			keytab[i].dtor = destructor;
			key_lock_put();
			*key = i;
			return 0;
		}
	}
	key_lock_put();
	return EAGAIN;
}

int pthread_key_delete(pthread_key_t key)
{
	if (key >= PTHREAD_KEYS_MAX || !keytab[key].used)
		return EINVAL;
	key_lock_get();
	keytab[key].used = 0;
	keytab[key].dtor = 0;
	key_lock_put();
	return 0;
}

void (*key_dtor(int key))(void *)
{
	if (key < 0 || key >= PTHREAD_KEYS_MAX || !keytab[key].used)
		return 0;
	return keytab[key].dtor;
}

void *pthread_getspecific(pthread_key_t key)
{
	if (key >= PTHREAD_KEYS_MAX)
		return 0;
	return __c23_tp()->tsd[key];
}

int pthread_setspecific(pthread_key_t key, const void *value)
{
	if (key >= PTHREAD_KEYS_MAX || !keytab[key].used)
		return EINVAL;
	__c23_tp()->tsd[key] = (void *)value;
	return 0;
}
