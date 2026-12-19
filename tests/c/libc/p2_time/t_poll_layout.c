#define _DEFAULT_SOURCE 1
// FEATURES: libc.poll.struct_pollfd libc.poll.nfds_t
#include <stddef.h>
#include <poll.h>
#include <stdio.h>

/* struct pollfd is the Linux x86-64 layout: 8 bytes, int fd at 0,
 * short events at 4, short revents at 6; nfds_t is unsigned long. */
int main(void) {
  struct pollfd p;
  if (sizeof(struct pollfd) != 8) return 1;
  if (offsetof(struct pollfd, fd) != 0) return 2;
  if (offsetof(struct pollfd, events) != 4) return 3;
  if (offsetof(struct pollfd, revents) != 6) return 4;
  if (sizeof(nfds_t) != 8) return 5;
  p.fd = 0; p.events = 0; p.revents = 0;   /* members exist and are assignable */
  printf("ok\n");
  return 0;
}
