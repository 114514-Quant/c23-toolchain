#define _DEFAULT_SOURCE 1
// FEATURES: libc.sys_select.fd_set libc.sys_select.FD_ZERO libc.sys_select.FD_SET libc.sys_select.FD_CLR libc.sys_select.FD_ISSET libc.sys_select.FD_SETSIZE
#include <sys/select.h>
#include <stdio.h>

/* fd_set is 1024 descriptor bits in 16 unsigned long words (128 bytes);
 * FD_SET/FD_CLR/FD_ISSET work across word boundaries. */
int main(void) {
  fd_set s;
  int d, hits;
  if (sizeof(fd_set) != 128) return 1;
  if (FD_SETSIZE != 1024) return 2;
  if (NFDBITS != 64) return 3;
  FD_ZERO(&s);
  hits = 0;
  for (d = 0; d < FD_SETSIZE; d += 63)
    if (FD_ISSET(d, &s)) hits++;
  if (hits != 0) return 3;
  FD_SET(0, &s);
  FD_SET(63, &s);
  FD_SET(64, &s);
  FD_SET(1023, &s);
  if (!FD_ISSET(0, &s) || !FD_ISSET(63, &s)) return 4;
  if (!FD_ISSET(64, &s) || !FD_ISSET(1023, &s)) return 5;
  if (FD_ISSET(1, &s) || FD_ISSET(62, &s) || FD_ISSET(65, &s)) return 6;
  FD_CLR(64, &s);
  if (FD_ISSET(64, &s)) return 7;
  if (!FD_ISSET(63, &s) || !FD_ISSET(1023, &s)) return 8;
  printf("ok\n");
  return 0;
}
