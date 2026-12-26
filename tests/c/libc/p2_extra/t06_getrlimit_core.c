// FEATURES: libc.sys_resource.getrlimit libc.sys_resource.RLIMIT_CORE libc.sys_resource.struct_rlimit
// getrlimit(RLIMIT_CORE) succeeds and reports a hard limit that is never
// below the soft limit.
#include <sys/resource.h>

int main(void) {
	struct rlimit rl;
	if (getrlimit(RLIMIT_CORE, &rl) != 0) return 1;
	if (rl.rlim_max < rl.rlim_cur) return 2;
	return 0;
}
