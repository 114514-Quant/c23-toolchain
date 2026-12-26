// FEATURES: libc.pthread.pthread_once libc.pthread.PTHREAD_ONCE_INIT
// A second pthread_once call on the same control does not re-run the
// initialiser, even after the first completed.
#include <pthread.h>

static pthread_once_t once = PTHREAD_ONCE_INIT;
static volatile int count;

static void init(void) { count++; }

int main(void) {
	pthread_once(&once, init);
	pthread_once(&once, init);
	if (count != 1)
		return 1;
	return 0;
}
