// FEATURES: libc.sys_resource.getrlimit libc.sys_resource.RLIMIT_NOFILE libc.sys_resource.struct_rlimit
// getrlimit(RLIMIT_NOFILE): at least the three standard descriptors are
// allowed, and the hard limit is never below the soft limit.
#include <sys/resource.h>

int main(void) {
	struct rlimit rl;
	if (getrlimit(RLIMIT_NOFILE, &rl) != 0) return 1;
	if (rl.rlim_cur < 3) return 2;
	if (rl.rlim_max < rl.rlim_cur) return 3;
	return 0;
}
