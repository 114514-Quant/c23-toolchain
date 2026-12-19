// FEATURES: libc.sys_resource.getrusage libc.sys_resource.struct_rusage
// An invalid who argument is rejected with -1 and EINVAL.
#include <errno.h>
#include <sys/resource.h>

int main(void) {
	struct rusage ru;
	errno = 0;
	if (getrusage(42, &ru) == 0) return 1;
	if (errno != EINVAL) return 2;
	errno = 0;
	if (getrusage(-5, &ru) == 0) return 3;
	if (errno != EINVAL) return 4;
	return 0;
}
