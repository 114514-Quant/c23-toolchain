/* c11_sync.c — C11 <threads.h> mtx_* and cnd_* (PH2-PTHREAD-SYNC).
 *
 * mtx_t is layout-identical to pthread_mutex_t and cnd_t to pthread_cond_t
 * (docs/PHASE2.md §Threads), so the objects are used in place: mtx_init
 * stores the matching pthread kind in the pthread mutex (mtx_timed maps to
 * a normal mutex — mtx_timedlock works on any kind here), and every other
 * function forwards to the pthread entry point, mapping error numbers to
 * the thrd_* result codes.
 */
#include <errno.h>
#include <pthread.h>
#include <threads.h>
#include <time.h>

static int to_thrd(int err)
{
	switch (err) {
	case 0:
		return thrd_success;
	case EBUSY:
		return thrd_busy;
	case ETIMEDOUT:
		return thrd_timedout;
	default:
		return thrd_error;
	}
}

int mtx_init(mtx_t *mtx, int type)
{
	if (!mtx)
		return thrd_error;
	int ptype;
	if (type == mtx_plain || type == mtx_timed)
		ptype = PTHREAD_MUTEX_NORMAL;
	else if (type == (mtx_plain | mtx_timed))
		ptype = PTHREAD_MUTEX_NORMAL;
	else if (type == mtx_recursive)
		ptype = PTHREAD_MUTEX_RECURSIVE;
	else if (type == (mtx_recursive | mtx_timed))
		ptype = PTHREAD_MUTEX_RECURSIVE;
	else
		return thrd_error;
	pthread_mutexattr_t attr;
	if (pthread_mutexattr_init(&attr) != 0)
		return thrd_error;
	pthread_mutexattr_settype(&attr, ptype);
	int r = pthread_mutex_init((pthread_mutex_t *)mtx, &attr);
	pthread_mutexattr_destroy(&attr);
	return r == 0 ? thrd_success : thrd_error;
}

void mtx_destroy(mtx_t *mtx)
{
	pthread_mutex_destroy((pthread_mutex_t *)mtx);
}

int mtx_lock(mtx_t *mtx)
{
	return to_thrd(pthread_mutex_lock((pthread_mutex_t *)mtx));
}

int mtx_trylock(mtx_t *mtx)
{
	return to_thrd(pthread_mutex_trylock((pthread_mutex_t *)mtx));
}

int mtx_timedlock(mtx_t *restrict mtx, const struct timespec *restrict ts)
{
	return to_thrd(pthread_mutex_timedlock((pthread_mutex_t *)mtx, ts));
}

int mtx_unlock(mtx_t *mtx)
{
	return to_thrd(pthread_mutex_unlock((pthread_mutex_t *)mtx));
}

int cnd_init(cnd_t *cond)
{
	return to_thrd(pthread_cond_init((pthread_cond_t *)cond, 0));
}

void cnd_destroy(cnd_t *cond)
{
	pthread_cond_destroy((pthread_cond_t *)cond);
}

int cnd_signal(cnd_t *cond)
{
	return to_thrd(pthread_cond_signal((pthread_cond_t *)cond));
}

int cnd_broadcast(cnd_t *cond)
{
	return to_thrd(pthread_cond_broadcast((pthread_cond_t *)cond));
}

int cnd_wait(cnd_t *cond, mtx_t *mtx)
{
	return to_thrd(pthread_cond_wait((pthread_cond_t *)cond, (pthread_mutex_t *)mtx));
}

int cnd_timedwait(cnd_t *restrict cond, mtx_t *restrict mtx,
		  const struct timespec *restrict ts)
{
	return to_thrd(pthread_cond_timedwait((pthread_cond_t *)cond, (pthread_mutex_t *)mtx, ts));
}
