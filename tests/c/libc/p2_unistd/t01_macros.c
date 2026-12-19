// FEATURES: libc.unistd.STDIN_FILENO libc.unistd.STDOUT_FILENO libc.unistd.STDERR_FILENO libc.unistd.F_OK libc.unistd.R_OK libc.unistd.W_OK libc.unistd.X_OK libc.unistd.SEEK_SET libc.unistd.SEEK_CUR libc.unistd.SEEK_END libc.unistd._SC_PAGESIZE libc.unistd._SC_NPROCESSORS_ONLN libc.unistd._SC_CLK_TCK libc.unistd._SC_OPEN_MAX libc.unistd._POSIX_VERSION libc.unistd.optarg libc.unistd.optind libc.unistd.opterr libc.unistd.optopt libc.unistd.environ
// EXIT: 0
// ORACLE: any
#define _GNU_SOURCE 1
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <string.h>
#include <errno.h>

int main(void) {
  if (STDIN_FILENO != 0 || STDOUT_FILENO != 1 || STDERR_FILENO != 2) return 1;
  if (F_OK != 0 || R_OK == W_OK || R_OK == X_OK || W_OK == X_OK) return 2;
  if (SEEK_SET == SEEK_CUR || SEEK_SET == SEEK_END || SEEK_CUR == SEEK_END) return 3;
  if (_POSIX_VERSION != 200809L) return 4;
  if (_SC_PAGESIZE == 0 || _SC_CLK_TCK == 0 || _SC_OPEN_MAX == 0 || _SC_NPROCESSORS_ONLN == 0) return 5;
  opterr = 0;
  optind = 1;
  (void)optarg;
  (void)optopt;
  if (environ == 0) return 6;
  return 0;
}
