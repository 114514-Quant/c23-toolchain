// FEATURES: libc.sys_resource.getrlimit libc.sys_resource.RLIMIT_STACK libc.sys_resource.struct_rlimit
// getrlimit(RLIMIT_STACK) returns a usable stack limit: a nonzero soft
// limit and a hard limit that is never below the soft limit.
#include <sys/resource.h>

int main(void) {
	struct rlimit rl;
	if (getrlimit(RLIMIT_STACK, &rl) != 0) return 1;
	if (rl.rlim_cur == 0) return 2;
	if (rl.rlim_max < rl.rlim_cur) return 3;   /* unsigned compare: RLIM_INFINITY is the maximum */
	return 0;
}
