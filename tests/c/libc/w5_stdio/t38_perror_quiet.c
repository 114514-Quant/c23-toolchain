// FEATURES: libc.stdio.perror
#include <stdio.h>
#include <errno.h>
int main(void) {
  /* perror writes to stderr only; stdout must stay empty */
  errno = 0;
  perror("perror-test");
  perror(NULL);
  perror("");
  return 0;
}
