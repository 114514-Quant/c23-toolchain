// FEATURES: libc.stdio.fopen libc.stdio.fclose libc.stdio.fputs libc.stdio.fread
// MODE: run
// Lua's interpreter pattern: hundreds of concurrent fopen() streams of the
// same file (600 here, far beyond any fixed pool of 16).  All must succeed,
// every write must land, all must close cleanly, and a further open must
// succeed afterwards.
#include <stdio.h>
#include <string.h>

#define N 600

static FILE *slots[N];

int main(void) {
  int i;
  for (i = 0; i < N; i++) {
    slots[i] = fopen("t98.dat", "w");
    if (slots[i] == NULL) {
      printf("fopen #%d of %d: FAIL\n", i, N);
      return 1;
    }
    if (fputs("x", slots[i]) == EOF) {
      printf("fputs #%d: FAIL\n", i);
      return 1;
    }
  }
  for (i = 0; i < N; i++)
    if (fclose(slots[i]) != 0) {
      printf("fclose #%d: FAIL\n", i);
      return 1;
    }
  /* every write landed: the last writer's "x" is the file content */
  FILE *r = fopen("t98.dat", "r");
  if (r == NULL) {
    printf("reopen: FAIL\n");
    return 1;
  }
  char buf[8] = { 0 };
  size_t n = fread(buf, 1, sizeof buf - 1, r);
  fclose(r);
  if (n != 1 || buf[0] != 'x') {
    printf("content after 600 writers: FAIL (n=%d)\n", (int)n);
    return 1;
  }
  printf("t98_many ok\n");
  return 0;
}
