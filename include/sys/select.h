/* <sys/select.h> — POSIX select/pselect (phase 2, ELEC-500).
 * OWNER: task PH2-POSIX-TIME.
 *
 * fd_set is the Linux x86-64 layout: 1024 descriptor bits stored as 16
 * unsigned long words (128 bytes), bit d = word d/64, mask 1UL << (d%64) —
 * the exact layout the select(2)/pselect6(2) system calls expect, so the
 * sets are passed to the kernel unchanged. */
#ifndef _SYS_SELECT_H
#define _SYS_SELECT_H

#include <time.h>       /* struct timespec */
#include <sys/time.h>   /* struct timeval (select's timeout) */

typedef long int __fd_mask;

#define __NFDBITS  (8 * (int) sizeof (__fd_mask))

typedef struct {
  __fd_mask __fds_bits[1024 / __NFDBITS];
} fd_set;

#define FD_SETSIZE 1024
#define NFDBITS    __NFDBITS

#define __FD_ELT(d)  ((d) / __NFDBITS)
#define __FD_MASK(d) ((__fd_mask) (1UL << ((d) % __NFDBITS)))

#define FD_ZERO(set) \
  do { \
    unsigned int __i; \
    fd_set *__s = (set); \
    for (__i = 0; __i < sizeof (fd_set) / sizeof (__fd_mask); ++__i) \
      __s->__fds_bits[__i] = 0; \
  } while (0)
#define FD_SET(d, set)   ((void) ((set)->__fds_bits[__FD_ELT (d)] |= __FD_MASK (d)))
#define FD_CLR(d, set)   ((void) ((set)->__fds_bits[__FD_ELT (d)] &= ~__FD_MASK (d)))
#define FD_ISSET(d, set) ((set)->__fds_bits[__FD_ELT (d)] & __FD_MASK (d))

#ifdef __cplusplus
extern "C" {
#endif

/* Wait until one of the descriptor sets becomes ready, a signal arrives, or
 * the timeout expires.  select's timeout is in/out on Linux (the kernel
 * writes the remaining time back); pselect's is not modified.  sigmask is a
 * pointer to a signal set in the kernel ABI layout (8 bytes, bit i = signal
 * i+1, the layout <signal.h>'s sigset_t uses); 0 leaves the signal mask
 * unchanged.  Returns the number of ready descriptors, 0 on timeout, or -1
 * with errno set (EINTR, EBADF, EINVAL). */
int select(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
           struct timeval *timeout);
int pselect(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
            const struct timespec *timeout, const void *sigmask);

#ifdef __cplusplus
}
#endif

#endif /* !_SYS_SELECT_H */
