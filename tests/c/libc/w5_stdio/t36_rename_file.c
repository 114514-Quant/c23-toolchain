// FEATURES: libc.stdio.rename libc.stdio.fopen libc.stdio.fgets
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t36_old.dat", "w");
  if (f == NULL) return 1;
  if (fputs("renamed", f) < 0) return 2;
  if (fclose(f) != 0) return 3;
  /* 7.21.4.2: rename returns 0 on success */
  if (rename("t36_old.dat", "t36_new.dat") != 0) return 4;
  f = fopen("t36_old.dat", "r");
  if (f != NULL) { fclose(f); return 5; }
  f = fopen("t36_new.dat", "r");
  if (f == NULL) return 6;
  char buf[16] = {0};
  if (fgets(buf, 16, f) != buf) return 7;
  for (int i = 0; i < 7; i++)
    if (buf[i] != "renamed"[i]) return 8;
  if (fclose(f) != 0) return 9;
  /* renaming a nonexistent file fails */
  if (rename("t36_no_such.dat", "t36_also.dat") == 0) return 10;
  return 0;
}
