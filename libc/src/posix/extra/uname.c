/* uname.c — uname(). lean-c23 phase 2 (ELEC-500, task PH2-POSIX-EXTRA).
 *
 * Direct SYS_uname (63): the kernel fills struct new_utsname, whose six
 * 65-byte string fields match struct utsname of <sys/utsname.h> exactly.
 * A NULL buf is reported as EFAULT by the kernel.
 */
#include <sys/utsname.h>
#include "../../internal/syscall.h"

int uname(struct utsname *buf)
{
	if (__syscall_ret(__syscall1(SYS_uname, (long)buf)) < 0)
		return -1;
	return 0;
}
