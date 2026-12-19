#define _DEFAULT_SOURCE 1
// FEATURES: libc.poll.poll libc.poll.POLLNVAL libc.poll.struct_pollfd
#include <poll.h>
#include <stdio.h>

/* poll ignores entries with fd < 0 and reports POLLNVAL for a closed fd. */
int main(void) {
  struct pollfd p[2];
  int n;
  p[0].fd = -1;     p[0].events = POLLIN;  p[0].revents = 0x55;
  p[1].fd = 123456; p[1].events = POLLIN;  p[1].revents = 0;
  n = poll(p, 2, 0);
  if (n != 1) return 1;              /* only the invalid entry is counted */
  if (p[0].revents != 0) return 2;   /* ignored entry: revents cleared */
  if (p[1].revents != POLLNVAL) return 3;
  printf("ok\n");
  return 0;
}
