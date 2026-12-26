// FEATURES: libc.sys_utsname.uname
// Two uname() calls return the same system identification.
#include <sys/utsname.h>
#include <string.h>

int main(void) {
	struct utsname a, b;
	if (uname(&a) != 0) return 1;
	if (uname(&b) != 0) return 2;
	if (strcmp(a.sysname, b.sysname) != 0) return 3;
	if (strcmp(a.release, b.release) != 0) return 4;
	if (strcmp(a.version, b.version) != 0) return 5;
	if (strcmp(a.machine, b.machine) != 0) return 6;
	return 0;
}
