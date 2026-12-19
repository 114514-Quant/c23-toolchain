// FEATURES: libc.unistd.dup libc.unistd.dup2 libc.unistd.write libc.unistd.read libc.unistd.lseek libc.unistd.close libc.unistd.unlink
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
  unlink("t05.dat");
  int fd = sys_open("t05.dat", O_RDWR | O_CREAT | O_TRUNC);
  if (fd < 0) return 1;
  int d = dup(fd);
  if (d < 0 || d == fd) return 2;
  if (write(d, "xy", 2) != 2) return 3;
  if (lseek(fd, 0, SEEK_END) != 2) return 4;  /* shared offset */
  if (close(fd) != 0) return 5;
  if (close(d) != 0) return 6;
  fd = sys_open("t05.dat", O_RDWR);
  if (fd < 0) return 7;
  int d2 = dup2(fd, 10);
  if (d2 != 10) return 8;
  char b[4] = {0, 0, 0, 0};
  if (read(10, b, 2) != 2 || b[0] != 'x') return 9;
  if (close(10) != 0) return 10;
  if (dup2(-1, 11) != -1) return 11;  /* EBADF, target untouched */
  if (close(fd) != 0) return 12;
  unlink("t05.dat");
  return 0;
}
