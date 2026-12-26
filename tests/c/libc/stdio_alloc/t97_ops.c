// FEATURES: libc.stdio.setvbuf libc.stdio.freopen libc.stdio_posix.fdopen libc.stdio.fwrite libc.stdio.fread
// MODE: run
// EXIT: 0
// TIMEOUT: 20
// ORACLE: any
// setvbuf(NULL) and freopen() must work on a private-pool stream (fdopen'd)
// exactly as on a plain fopen'd stream: the buffer must not be looked up by
// pointer arithmetic against a foreign pool.
// CFLAGS: -D_DEFAULT_SOURCE
#define _DEFAULT_SOURCE 1
#include <stdio.h>
#include <string.h>

int main(void) {
  int bad = 0;

  /* setvbuf(NULL) on an fdopen'd stream, then write through it */
  FILE *w = fopen("t97.txt", "w");
  FILE *g = fdopen(fileno(w), "w");
  setvbuf(g, NULL, _IOFBF, 0);
  fputs("hello", g);
  fflush(g);
  fclose(w);

  FILE *r = fopen("t97.txt", "r");
  char b[32] = { 0 };
  size_t n = r ? fread(b, 1, sizeof b - 1, r) : 0;
  if (r) fclose(r);
  if (n != 5 || strcmp(b, "hello") != 0) {
    printf("setvbuf on fdopen'd stream: FAIL (n=%d)\n", (int)n);
    bad = 1;
  }

  /* freopen a private-pool stream onto a file, then read through it */
  FILE *h = fopen("t97.txt", "r");
  FILE *p = fdopen(fileno(h), "r");
  p = freopen("t97.txt", "r", p);
  if (p == NULL) {
    printf("freopen on fdopen'd stream: FAIL (NULL)\n");
    return 1;
  }
  memset(b, 0, sizeof b);
  n = fread(b, 1, sizeof b - 1, p);
  if (n != 5 || strcmp(b, "hello") != 0) {
    printf("read after freopen on fdopen'd stream: FAIL (n=%d)\n", (int)n);
    bad = 1;
  }
  fclose(p);
  if (!bad)
    printf("t97_ops ok\n");
  return bad;
}
