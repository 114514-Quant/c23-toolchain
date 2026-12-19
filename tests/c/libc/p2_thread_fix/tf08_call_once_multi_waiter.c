// FEATURES: libc.threads.call_once libc.threads.once_flag libc.threads.ONCE_FLAG_INIT libc.threads.thrd_create libc.threads.thrd_join
// D4 regression via the C11 threads.h interface: call_once under a thread
// race must run the routine exactly once and let every caller — winner and
// waiters — return only after it completed.
// MODE: run
// TIMEOUT: 30
#include <threads.h>

static once_flag flag = ONCE_FLAG_INIT;
static mtx_t m;
static int init_calls;
static int passed_through;

static void init(void)
{
	mtx_lock(&m);
	init_calls++;
	mtx_unlock(&m);
	/* sleep ~50ms so the other threads become waiters, not late winners */
	struct timespec dl;
	timespec_get(&dl, TIME_UTC);
	dl.tv_nsec += 50 * 1000000L;
	if (dl.tv_nsec >= 1000000000L) {
		dl.tv_nsec -= 1000000000L;
		dl.tv_sec += 1;
	}
	mtx_t sleep_m;
	cnd_t sleep_c;
	mtx_init(&sleep_m, mtx_plain);
	cnd_init(&sleep_c);
	mtx_lock(&sleep_m);
	cnd_timedwait(&sleep_c, &sleep_m, &dl);
	mtx_unlock(&sleep_m);
}

static int worker(void *arg)
{
	(void)arg;
	call_once(&flag, init);
	mtx_lock(&m);
	if (init_calls != 1)
		passed_through -= 100;
	passed_through++;
	mtx_unlock(&m);
	return 0;
}

int main(void)
{
	if (mtx_init(&m, mtx_plain) != thrd_success)
		return 1;
	thrd_t t[6];
	for (int i = 0; i < 6; i++)
		if (thrd_create(&t[i], worker, 0) != thrd_success)
			return 2;
	for (int i = 0; i < 6; i++) {
		int res = -1;
		if (thrd_join(t[i], &res) != thrd_success)
			return 3;
		if (res)
			return 4 + res;
	}
	if (init_calls != 1)
		return 5;
	if (passed_through != 6)
		return 7;
	call_once(&flag, init); /* completed control: no-op */
	if (init_calls != 1)
		return 8;
	return 0;
}
