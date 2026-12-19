// FEATURES: libc.unistd.sysconf libc.unistd._SC_PAGESIZE libc.unistd._SC_NPROCESSORS_ONLN libc.unistd._SC_CLK_TCK libc.unistd._SC_OPEN_MAX libc.unistd._POSIX_VERSION
// sysconf() answers the basic configuration queries with sane values.
#define _GNU_SOURCE 1
#include <unistd.h>

int main(void) {
  long ps = sysconf(_SC_PAGESIZE);
  if (ps <= 0 || (ps & (ps - 1)) != 0) return 1;
  if (sysconf(_SC_CLK_TCK) <= 0) return 2;
  if (sysconf(_SC_OPEN_MAX) < 3) return 3;
  if (sysconf(_SC_NPROCESSORS_ONLN) < 1) return 4;
  if (sysconf(_SC_NPROCESSORS_CONF) < 1) return 5;
  if (sysconf(_SC_VERSION) != _POSIX_VERSION) return 6;
  if (sysconf(_SC_PAGE_SIZE) != ps) return 7;
  if (sysconf(_SC_JOB_CONTROL) != 1) return 8;
  if (sysconf(_SC_SAVED_IDS) != 1) return 9;
  if (sysconf(_SC_ARG_MAX) > 0) {
    /* fine */
  } else {
    return 10;
  }
  return 0;
}
