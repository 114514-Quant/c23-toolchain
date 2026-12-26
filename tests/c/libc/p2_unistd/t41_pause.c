// FEATURES: libc.unistd.pause libc.unistd.alarm
// pause() returns -1 with EINTR when a signal arrives.
#define _GNU_SOURCE 1
#include <unistd.h>
#include <signal.h>
#include <errno.h>

static volatile int fired = 0;

static void handler(int sig) {
  (void)sig;
  fired = 1;
}

int main(void) {
  if (signal(SIGALRM, handler) == SIG_ERR) return 1;
  alarm(1);
  int r = pause();
  if (r != -1) return 2;
  if (errno != EINTR) return 3;
  if (fired != 1) return 4;
  return 0;
}
