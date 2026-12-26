// FEATURES: libc.unistd.chown libc.unistd.fchown libc.unistd.lchown libc.unistd.getuid libc.unistd.getgid libc.unistd.close libc.unistd.unlink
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
  unlink("t17.dat");
  int fd = sys_open("t17.dat", O_RDWR | O_CREAT | O_TRUNC);
  if (fd < 0) return 1;
  uid_t u = getuid();
  gid_t g = getgid();
  if (chown("t17.dat", u, g) != 0) return 2;
  if (fchown(fd, u, g) != 0) return 3;
  if (lchown("t17.dat", u, g) != 0) return 4;
  close(fd);
  unlink("t17.dat");
  return 0;
}
