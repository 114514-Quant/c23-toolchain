// FEATURES: libc.unistd.ftruncate libc.unistd.truncate libc.unistd.lseek libc.unistd.write libc.unistd.close libc.unistd.unlink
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
  unlink("t10.dat");
  int fd = sys_open("t10.dat", O_RDWR | O_CREAT | O_TRUNC);
  if (fd < 0) return 1;
  if (write(fd, "0123456789", 10) != 10) return 2;
  if (ftruncate(fd, 5) != 0) return 3;
  if (lseek(fd, 0, SEEK_END) != 5) return 4;
  if (close(fd) != 0) return 5;
  if (truncate("t10.dat", 3) != 0) return 6;
  fd = sys_open("t10.dat", O_RDONLY);
  if (fd < 0) return 7;
  if (lseek(fd, 0, SEEK_END) != 3) return 8;
  if (close(fd) != 0) return 9;
  unlink("t10.dat");
  return 0;
}
