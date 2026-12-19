// FEATURES: libc.unistd.environ
// environ is a NULL-terminated array of "NAME=VALUE" strings.
#define _GNU_SOURCE 1
#include <string.h>
#include <unistd.h>

int main(void) {
  if (environ == 0) return 1;
  int n = 0;
  while (environ[n] != 0) {
    if (strchr(environ[n], '=') == 0) return 2;
    n++;
    if (n > 4096) return 3;   /* not NULL-terminated */
  }
  return 0;
}
