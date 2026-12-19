// FEATURES: libc.stdio.fscanf libc.stdio.fopen libc.stdio.fclose libc.stdio.fprintf libc.stdio.EOF
// ORACLE: any
#include <stdio.h>
int main(void) {
  FILE *f;
  int a = 0, b = 0;
  f = fopen("fscanf_failures.dat", "w");
  if (!f) return 1;
  if (fprintf(f, "12 x 34") < 0) return 2;
  fclose(f);
  f = fopen("fscanf_failures.dat", "r");
  if (!f) return 3;
  /* matching failure on 'x': 1 assignment */
  if (fscanf(f, "%d %d", &a, &b) != 1) return 4;
  if (a != 12) return 5;
  /* skip the bad character and read again */
  if (fscanf(f, "%*c%d", &b) != 1) return 6;
  if (b != 34) return 7;
  /* input exhausted: EOF */
  if (fscanf(f, "%d", &a) != EOF) return 8;
  fclose(f);
  return 0;
}
