// FEATURES: libc.unistd.pread libc.unistd.pwrite libc.unistd.lseek libc.unistd.write libc.unistd.read libc.unistd.close libc.unistd.unlink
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
  unlink("t11.dat");
  int fd = sys_open("t11.dat", O_RDWR | O_CREAT | O_TRUNC);
  if (fd < 0) return 1;
  if (write(fd, "abcdef", 6) != 6) return 2;
  if (pwrite(fd, "XY", 2, 2) != 2) return 3;
  char b[8];
  memset(b, 0, sizeof(b));
  if (pread(fd, b, 4, 1) != 4 || memcmp(b, "bXYe", 4) != 0) return 4;
  /* pread/pwrite must not move the file offset */
  if (lseek(fd, 0, SEEK_CUR) != 6) return 5;
  if (pread(fd, b, 6, 0) != 6 || memcmp(b, "abXYef", 6) != 0) return 6;
  /* pread past EOF returns 0 */
  if (pread(fd, b, 4, 100) != 0) return 7;
  if (close(fd) != 0) return 8;
  unlink("t11.dat");
  return 0;
}
