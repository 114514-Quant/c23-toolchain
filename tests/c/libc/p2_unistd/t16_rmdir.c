// FEATURES: libc.unistd.rmdir libc.unistd.unlink libc.unistd.syscall
// EXIT: 0
// ORACLE: any
#define _GNU_SOURCE 1
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <string.h>
#include <errno.h>

int main(void) {
  (void)syscall(SYS_mkdir, "t16.dir", (long)0777);
  if (rmdir("t16.dir") != 0) return 1;
  errno = 0;
  if (rmdir("t16.dir") == 0 || errno != ENOENT) return 2;
  return 0;
}
