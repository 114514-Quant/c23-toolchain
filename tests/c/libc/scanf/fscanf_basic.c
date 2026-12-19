// FEATURES: libc.stdio.fscanf libc.stdio.fopen libc.stdio.fclose libc.stdio.fprintf
// ORACLE: any
#include <stdio.h>
int main(void) {
  FILE *f;
  int a = 0, b = 0;
  double d = 0.0;
  char s[16] = {0};
  f = fopen("fscanf_basic.dat", "w");
  if (!f) return 1;
  if (fprintf(f, "10 2.5 text\n") < 0) return 2;
  fclose(f);
  f = fopen("fscanf_basic.dat", "r");
  if (!f) return 3;
  if (fscanf(f, "%d %lf %s", &a, &d, s) != 3) return 4;
  fclose(f);
  if (a != 10 || d != 2.5) return 5;
  if (s[0] != 't' || s[1] != 'e' || s[2] != 'x' || s[3] != 't' || s[4] != 0) return 6;
  return 0;
}
