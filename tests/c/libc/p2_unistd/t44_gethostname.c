// FEATURES: libc.unistd.gethostname
// gethostname() fills the buffer with the (non-empty) host name.
#define _GNU_SOURCE 1
#include <string.h>
#include <unistd.h>

int main(void) {
  char name[256];
  memset(name, 0, sizeof(name));
  if (gethostname(name, sizeof(name)) != 0) return 1;
  size_t len = strlen(name);
  if (len >= sizeof(name)) return 2;
  return 0;
}
