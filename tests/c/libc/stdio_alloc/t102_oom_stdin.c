// FEATURES: libc.stdio.getchar libc.stdio.fgets libc.stdio.snprintf
// STDIN: t102_oom_stdin_data.txt
// MODE: run
// TIMEOUT: 10
// Same always-failing program allocator: stdin can never get a read
// buffer, so getchar/fgets must fall back to unbuffered reads instead of
// reporting EOF.  Output goes through write() so it does not depend on
// stdout's own buffer state.
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdio.h>
#include <stddef.h>
#include <errno.h>
#include <unistd.h>

void *malloc(size_t n) { (void)n; errno = ENOMEM; return NULL; }
void free(void *p) { (void)p; }
void *calloc(size_t a, size_t b) { (void)a; (void)b; errno = ENOMEM; return NULL; }
void *realloc(void *p, size_t n) { (void)p; (void)n; errno = ENOMEM; return NULL; }
int main(void) {
  int a = getchar(), b = getchar();
  char line[16];
  char *g = fgets(line, sizeof line, stdin);
  char out[64];
  int k = snprintf(out, sizeof out, "a=%c b=%c rest=%s",
                   a, b, g ? line : "(null)");
  write(1, out, (size_t)k);
  return 0;
}
