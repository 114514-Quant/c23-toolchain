/* futex.c — LOCKED (Leader-owned, phase 2 / ELEC-500): futex helpers of libc/src/internal/thread.h. */
#include "syscall.h"
#include "thread.h"

#define FUTEX_WAIT 0
#define FUTEX_WAKE 1
#define FUTEX_WAIT_BITSET 9
#define FUTEX_PRIVATE_FLAG 128
#define FUTEX_CLOCK_REALTIME 256

int __futex_wait(volatile int *addr, int val, const struct timespec *timeout) {
  return (int)__syscall4(SYS_futex, (long)addr, FUTEX_WAIT | FUTEX_PRIVATE_FLAG, val, (long)timeout);
}

int __futex_wait_abs(volatile int *addr, int val, const struct timespec *abstime) {
  return (int)__syscall6(SYS_futex, (long)addr,
                         FUTEX_WAIT_BITSET | FUTEX_PRIVATE_FLAG | FUTEX_CLOCK_REALTIME, val,
                         (long)abstime, 0, -1L);
}

int __futex_wake(volatile int *addr, int n) {
  return (int)__syscall3(SYS_futex, (long)addr, FUTEX_WAKE | FUTEX_PRIVATE_FLAG, n);
}
