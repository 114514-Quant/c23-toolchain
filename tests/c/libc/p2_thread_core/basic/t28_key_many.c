// FEATURES: libc.pthread.pthread_key_create libc.pthread.pthread_key_delete
// FEATURES2: libc.pthread.pthread_setspecific libc.pthread.pthread_getspecific
// Many keys can be created; values are independent per key.
#include <pthread.h>
#include <stddef.h>

#define KEYS 16

static pthread_key_t keys[KEYS];

int main(void) {
	for (int i = 0; i < KEYS; i++)
		if (pthread_key_create(&keys[i], 0))
			return 1;
	for (int i = 0; i < KEYS; i++)
		if (pthread_setspecific(keys[i], (void *)(long)(i + 1)))
			return 2;
	for (int i = 0; i < KEYS; i++)
		if ((long)pthread_getspecific(keys[i]) != i + 1)
			return 3;
	for (int i = 0; i < KEYS; i++)
		if (pthread_key_delete(keys[i]))
			return 4;
	return 0;
}
