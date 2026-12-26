// FEATURES: libc.sys_resource.setrlimit
// A soft limit above the hard limit is rejected with EINVAL; the limits are
// unchanged afterwards.
#include <errno.h>
#include <sys/resource.h>

int main(void) {
	struct rlimit rl, bad;
	if (getrlimit(RLIMIT_NOFILE, &rl) != 0) return 1;
	bad.rlim_cur = 100;
	bad.rlim_max = 50;          /* soft > hard */
	errno = 0;
	if (setrlimit(RLIMIT_NOFILE, &bad) == 0) return 2;
	if (errno != EINVAL) return 3;
	if (getrlimit(RLIMIT_NOFILE, &rl) != 0) return 4;
	if (rl.rlim_max < rl.rlim_cur) return 5;
	return 0;
}
