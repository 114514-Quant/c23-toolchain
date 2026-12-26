// FEATURES: libc.sys_resource.getrlimit libc.sys_resource.setrlimit libc.sys_resource.RLIMIT_CORE libc.sys_resource.struct_rlimit
// setrlimit() can lower RLIMIT_CORE to {0, 0} (disable core dumps) and the
// change is visible to a following getrlimit().
#include <sys/resource.h>

int main(void) {
	struct rlimit rl;
	if (getrlimit(RLIMIT_CORE, &rl) != 0) return 1;
	if (rl.rlim_max < rl.rlim_cur) return 2;
	{
		struct rlimit off;
		off.rlim_cur = 0;
		off.rlim_max = 0;
		if (setrlimit(RLIMIT_CORE, &off) != 0) return 3;
	}
	if (getrlimit(RLIMIT_CORE, &rl) != 0) return 4;
	if (rl.rlim_cur != 0 || rl.rlim_max != 0) return 4;
	return 0;
}
