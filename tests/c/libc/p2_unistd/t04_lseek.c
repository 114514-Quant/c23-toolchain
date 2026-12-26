// FEATURES: libc.unistd.lseek libc.unistd.write libc.unistd.read libc.unistd.close libc.unistd.unlink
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
  unlink("t04.dat");
  int fd = sys_open("t04.dat", O_RDWR | O_CREAT | O_TRUNC);
  if (fd < 0) return 1;
  if (write(fd, "abcdef", 6) != 6) return 2;
  if (lseek(fd, 0, SEEK_END) != 6) return 3;
  if (lseek(fd, 2, SEEK_SET) != 2) return 4;
  char b[3] = {0, 0, 0};
  if (read(fd, b, 2) != 2 || b[0] != 'c' || b[1] != 'd') return 5;
  if (lseek(fd, 1, SEEK_CUR) != 5) return 6;
  if (read(fd, b, 1) != 1 || b[0] != 'f') return 7;
  if (lseek(fd, -6, SEEK_END) != 0) return 8;
  if (close(fd) != 0) return 9;
  unlink("t04.dat");
  return 0;
}
