/* sys/utsname.h — POSIX §2.2.1 (uname). lean-c23 phase 2 (ELEC-500, task PH2-POSIX-EXTRA).
 *
 * Declares struct utsname and uname(). The structure layout is the Linux
 * kernel ABI: uname(2) (SYS_uname 63) fills a struct new_utsname whose six
 * string fields are 65 bytes each (include/uapi/linux/utsname.h), so the
 * fields here must stay 65 bytes or the kernel copy overruns the object.
 * Field contents are kernel-provided strings, always NUL-terminated.
 */
#ifndef _C23_SYS_UTSNAME_H
#define _C23_SYS_UTSNAME_H

struct utsname {
	char sysname[65];    /* operating system name ("Linux") */
	char nodename[65];   /* name within the network */
	char release[65];    /* operating system release */
	char version[65];    /* operating system version */
	char machine[65];    /* hardware identifier ("x86_64") */
	char domainname[65]; /* NIS/YP domain name */
};

int uname(struct utsname *buf);

#endif /* !_C23_SYS_UTSNAME_H */
