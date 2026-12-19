// FEATURES: libc.pthread.pthread_exit
// pthread_exit in the main thread ends only the main thread; with no other
// threads alive the process exits with status 0 (the retval is the thread's
// join value, not the process exit status). The rest of main never runs.
// EXIT: 0
#include <pthread.h>

int main(void) {
	pthread_exit((void *)7);
	return 0;
}
