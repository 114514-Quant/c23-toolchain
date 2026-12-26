// FEATURES: libc.sched.sched_yield
// sched_yield returns 0 and a yielding thread still makes progress.
#include <sched.h>

static volatile int progress;

int main(void) {
	for (int i = 0; i < 10; i++) {
		if (sched_yield() != 0)
			return 1;
		progress++;
	}
	if (progress != 10)
		return 2;
	return 0;
}
