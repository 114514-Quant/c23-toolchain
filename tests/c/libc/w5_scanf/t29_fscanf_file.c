// FEATURES: libc.stdio.fscanf libc.stdio.fopen libc.stdio.fclose libc.stdio.fprintf
/* fscanf from a real file, mixed conversions */
#include <stdio.h>
int main(void) {
  FILE *f;
  int a = 0, b = 0;
  double d = 0.0;
  char s[16] = {0};
  f = fopen("t29_data.txt", "w");
  if (!f) return 1;
  if (fprintf(f, "7 2.25 word\n-3\n") < 0) return 2;
  fclose(f);
  f = fopen("t29_data.txt", "r");
  if (!f) return 3;
  if (fscanf(f, "%d %lf %s", &a, &d, s) != 3) return 4;
  if (a != 7 || d != 2.25) return 5;
  if (s[0] != 'w' || s[4] != 0) return 6;
  if (fscanf(f, "%d", &b) != 1 || b != -3) return 7;
  /* EOF at the next conversion */
  if (fscanf(f, "%d", &b) != EOF) return 8;
  fclose(f);
  return 0;
}
