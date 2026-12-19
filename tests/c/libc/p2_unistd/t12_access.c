// FEATURES: libc.unistd.access libc.unistd.faccessat libc.unistd.F_OK libc.unistd.R_OK libc.unistd.W_OK libc.unistd.X_OK libc.unistd.syscall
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

#define X_OK_ 1
int main(void) {
  unlink("t12.dat");
  int fd = sys_open("t12.dat", O_RDWR | O_CREAT | O_TRUNC);
  if (fd < 0) return 1;
  close(fd);
  if (access("t12.dat", F_OK) != 0) return 2;
  if (access("t12.dat", R_OK) != 0) return 3;
  if (access("t12.dat", W_OK) != 0) return 4;
  errno = 0;
  if (access("t12.missing", F_OK) == 0 || errno != ENOENT) return 5;
  if (faccessat(AT_FDCWD_, "t12.dat", F_OK, 0) != 0) return 6;
  if (faccessat(AT_FDCWD_, "t12.missing", F_OK, 0) != -1) return 7;
  unlink("t12.dat");
  return 0;
}
