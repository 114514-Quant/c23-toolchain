// FEATURES: libc.unistd.dup3 libc.unistd.write libc.unistd.read libc.unistd.close libc.unistd.unlink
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

#define O_CLOEXEC_ 02000000
int main(void) {
  unlink("t06.dat");
  int fd = sys_open("t06.dat", O_RDWR | O_CREAT | O_TRUNC);
  if (fd < 0) return 1;
  int d = dup3(fd, 12, O_CLOEXEC_);
  if (d != 12) return 2;
  if (write(d, "z", 1) != 1) return 3;
  if (lseek(fd, 0, SEEK_SET) != 0) return 4;
  char b[2] = {0, 0};
  if (read(fd, b, 1) != 1 || b[0] != 'z') return 5;
  if (close(d) != 0) return 6;
  if (close(fd) != 0) return 7;
  unlink("t06.dat");
  return 0;
}
