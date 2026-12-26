// FEATURES: libc.unistd.sleep libc.unistd.usleep libc.unistd.alarm
// sleep(0)/usleep() return 0; alarm() reports the previous remaining time.
#define _GNU_SOURCE 1
#include <unistd.h>

int main(void) {
  if (sleep(0) != 0) return 1;
  if (usleep(2000) != 0) return 2;
  if (alarm(0) != 0) return 3;    /* no previous alarm */
  if (alarm(100) != 0) return 4;  /* set one */
  if (alarm(0) != 100) return 5;  /* cancel it, previous was 100 */
  return 0;
}
