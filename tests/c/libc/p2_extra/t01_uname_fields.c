#define _GNU_SOURCE 1
// FEATURES: libc.sys_utsname.uname libc.sys_utsname.struct_utsname
// uname() fills every field of struct utsname with NUL-terminated kernel
// strings; sysname is "Linux" and machine is "x86_64" on the target.
#include <sys/utsname.h>
#include <string.h>

int main(void) {
	struct utsname u;
	if (uname(&u) != 0) return 1;
	if (strcmp(u.sysname, "Linux") != 0) return 2;
	if (strcmp(u.machine, "x86_64") != 0) return 3;
	if (u.nodename[0] == '\0') return 4;
	if (u.release[0] == '\0') return 5;
	if (u.version[0] == '\0') return 6;
	/* every field must be NUL-terminated within its 65 bytes */
	if (memchr(u.sysname, 0, 65) == 0) return 7;
	if (memchr(u.nodename, 0, 65) == 0) return 8;
	if (memchr(u.release, 0, 65) == 0) return 9;
	if (memchr(u.version, 0, 65) == 0) return 10;
	if (memchr(u.machine, 0, 65) == 0) return 11;
	if (memchr(u.domainname, 0, 65) == 0) return 12;
	return 0;
}
