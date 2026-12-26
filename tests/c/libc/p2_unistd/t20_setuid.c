// FEATURES: libc.unistd.setuid libc.unistd.setgid libc.unistd.getuid libc.unistd.getgid
// EXIT: 0
// ORACLE: any
#define _GNU_SOURCE 1
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <string.h>
#include <errno.h>

int main(void) {
if (setuid(getuid()) != 0) return 1;
  if (setgid(getgid()) != 0) return 2;
  return 0;
}
