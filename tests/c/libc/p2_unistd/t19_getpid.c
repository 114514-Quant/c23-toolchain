// FEATURES: libc.unistd.getpid libc.unistd.getppid libc.unistd.getuid libc.unistd.geteuid libc.unistd.getgid libc.unistd.getegid
// EXIT: 0
// ORACLE: any
#define _GNU_SOURCE 1
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <string.h>
#include <errno.h>

int main(void) {
pid_t me = getpid();
  if (me <= 0) return 1;
  if (getppid() <= 0) return 2;
  if (getpid() != me) return 3;
  (void)getuid(); (void)geteuid(); (void)getgid(); (void)getegid();
  if (geteuid() != getuid()) return 4;   /* no setuid in the test harness */
  if (getegid() != getgid()) return 5;
  return 0;
}
