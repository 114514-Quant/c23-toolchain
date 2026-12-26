#define _DEFAULT_SOURCE 1
/* gettimeofday.c — <sys/time.h>: gettimeofday().
 * lean-c23 PH2-POSIX-TIME (task PH2-POSIX-TIME).
 *
 * SYS_gettimeofday fills struct timeval (Linux x86-64 layout, see
 * <sys/time.h>) and ignores the tz argument, which Linux keeps only for
 * compatibility.
 */
#include <sys/time.h>
#include "../../internal/syscall.h"

int gettimeofday(struct timeval *tv, void *tz)
{
	return __syscall_ret(__syscall2(SYS_gettimeofday, (long)tv, (long)tz));
}
