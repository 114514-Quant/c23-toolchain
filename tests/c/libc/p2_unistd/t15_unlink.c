// FEATURES: libc.unistd.unlink libc.unistd.unlinkat libc.unistd.access libc.unistd.F_OK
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
  unlink("t15.a"); unlink("t15.b");
  int fd = sys_open("t15.a", O_RDWR | O_CREAT | O_TRUNC);
  if (fd < 0) return 1;
  close(fd);
  fd = sys_open("t15.b", O_RDWR | O_CREAT | O_TRUNC);
  if (fd < 0) return 2;
  close(fd);
  if (unlink("t15.a") != 0) return 3;
  if (access("t15.a", F_OK) == 0) return 4;
  if (unlinkat((-100), "t15.b", 0) != 0) return 5;
  if (access("t15.b", F_OK) == 0) return 6;
  return 0;
}
