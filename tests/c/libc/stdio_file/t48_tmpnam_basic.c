// FEATURES: libc.stdio.tmpnam libc.stdio.L_tmpnam
#include <stdio.h>
#include <string.h>
int main(void) {
  /* tmpnam(NULL) returns a pointer to a non-empty name */
  char *n = tmpnam(NULL);
  if (n == NULL) return 1;
  size_t len = strlen(n);
  if (len == 0) return 2;
  /* tmpnam(buf) fills the caller's buffer and returns it */
  char buf[L_tmpnam];
  char *r = tmpnam(buf);
  if (r != buf) return 3;
  if (strlen(buf) == 0) return 4;
  if (strlen(buf) >= L_tmpnam) return 5;
  return 0;
}
