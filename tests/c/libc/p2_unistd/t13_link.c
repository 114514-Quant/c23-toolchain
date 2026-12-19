// FEATURES: libc.unistd.link libc.unistd.linkat libc.unistd.write libc.unistd.read libc.unistd.close libc.unistd.unlink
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

#define AT_FDCWD2_ (-100)
int main(void) {
  unlink("t13.a"); unlink("t13.b"); unlink("t13.c");
  int fd = sys_open("t13.a", O_RDWR | O_CREAT | O_TRUNC);
  if (fd < 0) return 1;
  if (write(fd, "hard", 4) != 4) return 2;
  close(fd);
  if (link("t13.a", "t13.b") != 0) return 3;
  fd = sys_open("t13.b", O_RDONLY);
  if (fd < 0) return 4;
  char b[8];
  memset(b, 0, sizeof(b));
  if (read(fd, b, 4) != 4 || memcmp(b, "hard", 4) != 0) return 5;
  close(fd);
  if (linkat(AT_FDCWD_, "t13.a", AT_FDCWD_, "t13.c", 0) != 0) return 6;
  if (access("t13.c", F_OK) != 0) return 7;
  unlink("t13.a"); unlink("t13.b"); unlink("t13.c");
  return 0;
}
