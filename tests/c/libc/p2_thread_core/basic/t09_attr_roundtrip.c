// FEATURES: libc.pthread.pthread_attr_init libc.pthread.pthread_attr_destroy
// FEATURES2: libc.pthread.pthread_attr_setstacksize libc.pthread.pthread_attr_getstacksize
// FEATURES3: libc.pthread.pthread_attr_setdetachstate libc.pthread.pthread_attr_getdetachstate
// Attribute round-trips and the EINVAL cases.
#include <pthread.h>
#include <errno.h>

int main(void) {
	pthread_attr_t a;
	size_t ss;
	int ds;
	if (pthread_attr_init(&a))
		return 1;
	if (pthread_attr_setstacksize(&a, 65536))
		return 2;
	if (pthread_attr_getstacksize(&a, &ss) || ss != 65536)
		return 3;
	if (pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED))
		return 4;
	if (pthread_attr_getdetachstate(&a, &ds) || ds != PTHREAD_CREATE_DETACHED)
		return 5;
	if (pthread_attr_setdetachstate(&a, PTHREAD_CREATE_JOINABLE))
		return 6;
	if (pthread_attr_getdetachstate(&a, &ds) || ds != PTHREAD_CREATE_JOINABLE)
		return 7;
	if (pthread_attr_setstacksize(&a, 100) == 0) /* < PTHREAD_STACK_MIN */
		return 8;
	if (pthread_attr_setdetachstate(&a, 42) == 0) /* invalid state */
		return 9;
	if (pthread_attr_destroy(&a))
		return 10;
	return 0;
}
