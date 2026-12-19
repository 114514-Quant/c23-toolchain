// FEATURES: libc.pthread.pthread_key_create libc.pthread.pthread_key_delete
// Operations on deleted keys fail; keys can keep being created after a
// deletion frees a slot.
#include <pthread.h>
#include <errno.h>

int main(void) {
	pthread_key_t k1, k2;
	if (pthread_key_create(&k1, 0))
		return 1;
	if (pthread_key_create(&k2, 0))
		return 2;
	if (pthread_key_delete(k1))
		return 3;
	if (pthread_getspecific(k1) != 0)
		return 4;
	if (pthread_setspecific(k1, (void *)1L) == 0)
		return 5; /* deleted key */
	if (pthread_key_delete(k1) == 0)
		return 6; /* already deleted */
	if (pthread_setspecific(k2, (void *)2L))
		return 7;
	if (pthread_getspecific(k2) != (void *)2L)
		return 8;
	if (pthread_key_delete(k2))
		return 9;
	/* slot freed by the deletions above must still be creatable */
	pthread_key_t k3;
	if (pthread_key_create(&k3, 0))
		return 10;
	if (pthread_key_delete(k3))
		return 11;
	return 0;
}
