// FEATURES: libc.sys_resource.getrusage
// RUSAGE_CHILDREN with no waited-for children reports all-zero usage.
#include <sys/resource.h>

int main(void) {
	struct rusage ru;
	if (getrusage(RUSAGE_CHILDREN, &ru) != 0) return 1;
	if (ru.ru_utime.tv_sec != 0 || ru.ru_utime.tv_usec != 0) return 2;
	if (ru.ru_stime.tv_sec != 0 || ru.ru_stime.tv_usec != 0) return 3;
	if (ru.ru_maxrss != 0) return 4;
	if (ru.ru_minflt != 0 || ru.ru_majflt != 0) return 5;
	if (ru.ru_nvcsw != 0 || ru.ru_nivcsw != 0) return 6;
	return 0;
}
