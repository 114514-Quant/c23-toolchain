// FEATURES: libc.stdio.perror libc.stdio.freopen libc.stdio.stderr
#include <stdio.h>
#include <string.h>
int main(void) {
  /* redirect stderr to a file so perror's output can be checked */
  FILE *f = fopen("t57_err.txt", "wb");
  if (f == NULL) return 1;
  if (fclose(f) != 0) return 2;
  if (freopen("t57_err.txt", "w", stderr) != stderr) return 3;
  /* errno is 0 at program startup; perror still writes "s: message\n" */
  perror("prefix");
  if (fflush(stderr) != 0) return 4;
  f = fopen("t57_err.txt", "rb");
  if (f == NULL) return 5;
  char buf[256];
  size_t n = fread(buf, 1, sizeof buf - 1, f);
  if (n == 0) return 6;
  buf[n] = '\0';
  if (strncmp(buf, "prefix:", 7) != 0) return 7;
  if (buf[n - 1] != '\n') return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
