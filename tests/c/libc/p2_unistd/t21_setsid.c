// FEATURES: libc.unistd.setsid libc.unistd.getsid libc.unistd.getpid
// EXIT: 0
// ORACLE: any
#define _GNU_SOURCE 1
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <string.h>
#include <errno.h>

int main(void) {
pid_t s1 = getsid(0);
  pid_t s2 = getsid(getpid());
  if (s1 <= 0 || s1 != s2) return 1;
  pid_t r = setsid();
  if (r == (pid_t)-1) {
    if (errno != EPERM) return 2;   /* already a session leader: fine */
  }
  return 0;
}
