// FEATURES: libc.unistd.getcwd libc.unistd.chdir libc.unistd.fchdir libc.unistd.close
// EXIT: 0
// ORACLE: any
#define _GNU_SOURCE 1
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <string.h>
#include <errno.h>
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR   2
#define O_CREAT  0100
#define O_TRUNC  01000
#define AT_FDCWD_ (-100)

static int sys_open(const char *path, int flags) {
  return (int)syscall(SYS_open, path, (long)flags, (long)0644);
}

int main(void) {
  char a[512], b[512], c[512];
  if (getcwd(a, sizeof(a)) == 0) return 1;
  if (chdir(a) != 0) return 2;
  if (getcwd(b, sizeof(b)) == 0) return 3;
  if (strcmp(a, b) != 0) return 4;
  int fd = sys_open(a, O_RDONLY);
  if (fd < 0) return 5;
  if (chdir("..") != 0) return 6;
  if (fchdir(fd) != 0) return 7;
  if (getcwd(c, sizeof(c)) == 0) return 8;
  if (strcmp(a, c) != 0) return 9;
  close(fd);
  return 0;
}
