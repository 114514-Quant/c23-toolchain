/* rlimit.c — getrlimit(), setrlimit() and getrusage(). lean-c23 phase 2
 * (ELEC-500, task PH2-POSIX-EXTRA).
 *
 * Direct kernel calls with the x86-64 ABI structures of <sys/resource.h>:
 * SYS_getrlimit (97) / SYS_setrlimit (160) take struct rlimit (two unsigned
 * long), SYS_getrusage (98) fills struct rusage (two struct timeval and
 * fourteen long counters). The who argument of getrusage passes through
 * unchanged (RUSAGE_SELF 0, RUSAGE_CHILDREN -1, RUSAGE_THREAD 1).
 */
#include <sys/resource.h>
#include "../../internal/syscall.h"

int getrlimit(int resource, struct rlimit *rlp)
{
	if (__syscall_ret(__syscall2(SYS_getrlimit, resource, (long)rlp)) < 0)
		return -1;
	return 0;
}

int setrlimit(int resource, const struct rlimit *rlp)
{
	if (__syscall_ret(__syscall2(SYS_setrlimit, resource, (long)rlp)) < 0)
		return -1;
	return 0;
}

int getrusage(int who, struct rusage *r_usage)
{
	if (__syscall_ret(__syscall2(SYS_getrusage, who, (long)r_usage)) < 0)
		return -1;
	return 0;
}
