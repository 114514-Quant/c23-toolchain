// FEATURES: libc.unistd.getpgrp libc.unistd.setpgid libc.unistd.getpgid libc.unistd.getpid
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
  pid_t pg = getpgrp();
  if (pg <= 0) return 1;
  if (getpgid(0) != pg) return 2;
  if (getpgid(me) != pg) return 3;
  /* moving to the current group is a no-op and must succeed */
  if (setpgid(me, pg) != 0) return 4;
  if (getpgid(me) != pg) return 5;
  return 0;
}
