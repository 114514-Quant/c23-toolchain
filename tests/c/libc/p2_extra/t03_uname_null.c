// FEATURES: libc.sys_utsname.uname
// uname(NULL) fails with -1 and EFAULT (the kernel cannot copy to a bad
// address).
#include <sys/utsname.h>
#include <errno.h>

int main(void) {
	errno = 0;
	if (uname((struct utsname *)0) == 0) return 1;
	if (errno != EFAULT) return 2;
	return 0;
}
