#define _DEFAULT_SOURCE 1
/* mman.c — <sys/mman.h>: mmap(), munmap(), mprotect(), msync(), madvise()
 * and mremap().  lean-c23 (task PH2-POSIX-TIME).
 *
 * Thin wrappers over the Linux x86-64 system calls; the flag values of
 * <sys/mman.h> are the kernel values, so nothing is translated.  mmap and
 * mremap return the address directly (or MAP_FAILED after __syscall_ret set
 * errno); the rest use the -1-plus-errno convention.
 */
#include <sys/mman.h>
#include <errno.h>
#include <stdarg.h>
#include "../../internal/syscall.h"

void *mmap(void *addr, size_t length, int prot, int flags, int fd,
           off_t offset)
{
	long r = __syscall6(SYS_mmap, (long)addr, (long)length, prot, flags,
	                    fd, (long)offset);

	if (__syscall_ret(r) < 0)
		return MAP_FAILED;
	return (void *)r;
}

int munmap(void *addr, size_t length)
{
	return (int)__syscall_ret(__syscall2(SYS_munmap, (long)addr,
	                                     (long)length));
}

int mprotect(void *addr, size_t length, int prot)
{
	return (int)__syscall_ret(__syscall3(SYS_mprotect, (long)addr,
	                                     (long)length, prot));
}

int msync(void *addr, size_t length, int flags)
{
	return (int)__syscall_ret(__syscall3(SYS_msync, (long)addr,
	                                     (long)length, flags));
}

int madvise(void *addr, size_t length, int advice)
{
	return (int)__syscall_ret(__syscall3(SYS_madvise, (long)addr,
	                                     (long)length, advice));
}

void *mremap(void *old_address, size_t old_size, size_t new_size, int flags,
             ...)
{
	va_list ap;
	void *new_address = 0;
	long r;

	if (flags & MREMAP_FIXED) {
		va_start(ap, flags);
		new_address = va_arg(ap, void *);
		va_end(ap);
	}
	r = __syscall5(SYS_mremap, (long)old_address, (long)old_size,
	               (long)new_size, flags, (long)new_address);
	if (__syscall_ret(r) < 0)
		return MAP_FAILED;
	return (void *)r;
}
