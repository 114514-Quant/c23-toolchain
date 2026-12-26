// FEATURES: libc.sys_resource.getrlimit libc.sys_resource.struct_rlimit
// Out-of-range resource indices are rejected with EINVAL (the kernel has
// RLIM_NLIMITS = 16 resources, indices 0..15).
#include <errno.h>
#include <sys/resource.h>

int main(void) {
	struct rlimit rl;
	errno = 0;
	if (getrlimit(16, &rl) == 0) return 1;
	if (errno != EINVAL) return 2;
	errno = 0;
	if (getrlimit(-1, &rl) == 0) return 3;
	if (getrlimit(-1, &rl) != -1) return 3;
	if (errno != EINVAL) return 4;
	return 0;
}
