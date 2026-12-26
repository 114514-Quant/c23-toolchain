// FEATURES: libc.errno.errno libc.string.strerror
// MODE: run
// ORACLE: gcc
// errno constants have the Linux x86-64 values (the kernel returns -errno with this numbering, so
// libc results compare equal to what the kernel reports); strerror() uses the glibc wordings
// (FIX-P2-MAN14, ELEC-500: EAFNOSUPPORT was 106 = EISCONN, ETIMEDOUT was 145).
#include <errno.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  printf("%d %d %d %d %d %d\n", EAFNOSUPPORT, EISCONN, ETIMEDOUT, ECONNREFUSED, EAGAIN, EINTR);
  printf("%s\n%s\n", strerror(EISCONN), strerror(ETIMEDOUT));
  return 0;
}
