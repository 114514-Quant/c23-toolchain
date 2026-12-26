// FEATURES: libc.sys_resource.getrusage libc.sys_resource.RUSAGE_SELF libc.sys_resource.struct_rusage
// getrusage(RUSAGE_SELF) reports nonnegative times and counters with a
// sane microsecond field, and a nonzero peak resident set size.
#include <sys/resource.h>

static void burn(volatile long *sink) {
	long i;
	for (i = 0; i < 200000; i++)
		*sink += i * 3;
}

int main(void) {
	struct rusage ru;
	volatile long sink = 0;
	burn(&sink);
	if (getrusage(RUSAGE_SELF, &ru) != 0) return 1;
	if (ru.ru_utime.tv_sec < 0 || ru.ru_stime.tv_sec < 0) return 2;
	if (ru.ru_utime.tv_usec < 0 || ru.ru_utime.tv_usec >= 1000000) return 3;
	if (ru.ru_stime.tv_usec < 0 || ru.ru_stime.tv_usec >= 1000000) return 4;
	if (ru.ru_minflt < 0 || ru.ru_majflt < 0) return 5;
	if (ru.ru_nvcsw < 0 || ru.ru_nivcsw < 0) return 6;
	if (ru.ru_maxrss <= 0) return 7;   /* the process has resident pages */
	if (sink == 42) return 8;          /* keep the loop, not a real check */
	return 0;
}
