// FEATURES: libc.unistd.read libc.unistd.write libc.unistd.close libc.unistd.unlink libc.unistd.syscall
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
  unlink("t03.dat");
  int fd = sys_open("t03.dat", O_RDWR | O_CREAT | O_TRUNC);
  if (fd < 0) return 1;
  const char msg[] = "hello unistd";
  ssize_t w = write(fd, msg, sizeof(msg) - 1);
  if (w != (ssize_t)(sizeof(msg) - 1)) { close(fd); return 2; }
  if (close(fd) != 0) return 3;
  fd = sys_open("t03.dat", O_RDWR);
  if (fd < 0) return 4;
  char buf[16];
  memset(buf, 0, sizeof(buf));
  ssize_t r = read(fd, buf, sizeof(buf));
  if (r != (ssize_t)(sizeof(msg) - 1) || memcmp(buf, msg, sizeof(msg) - 1) != 0) { close(fd); return 5; }
  if (close(fd) != 0) return 6;
  if (unlink("t03.dat") != 0) return 7;
  return 0;
}
