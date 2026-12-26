// FEATURES: libc.unistd.syscall libc.unistd.getpid libc.unistd.getuid libc.unistd.getgid
// syscall() reaches the same kernel calls as the libc wrappers.
#define _GNU_SOURCE 1
#include <unistd.h>
#include <sys/syscall.h>

int main(void) {
  if ((pid_t)syscall(SYS_getpid) != getpid()) return 1;
  if ((uid_t)syscall(SYS_getuid) != getuid()) return 2;
  if ((gid_t)syscall(SYS_getgid) != getgid()) return 3;
  if (syscall(SYS_getppid) != (long)getppid()) return 4;
  return 0;
}
