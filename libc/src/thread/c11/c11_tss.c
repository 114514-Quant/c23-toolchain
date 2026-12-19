/* c11_tss.c — C11 <threads.h> tss_* (thread-specific storage).
 *
 * tss_t is pthread_key_t and the values live in the per-thread TCB, so
 * tss_* forwards to the pthread key table of libc/src/thread/core/.
 */
#include <pthread.h>
#include <threads.h>

int tss_create(tss_t *key, tss_dtor_t dtor)
{
	return pthread_key_create((pthread_key_t *)key, dtor) == 0 ? thrd_success : thrd_nomem;
}

void tss_delete(tss_t key)
{
	pthread_key_delete((pthread_key_t)key);
}

void *tss_get(tss_t key)
{
	return pthread_getspecific((pthread_key_t)key);
}

int tss_set(tss_t key, void *val)
{
	return pthread_setspecific((pthread_key_t)key, val) == 0 ? thrd_success : thrd_error;
}
