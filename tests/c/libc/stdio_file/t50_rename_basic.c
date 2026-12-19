// FEATURES: libc.stdio.rename libc.stdio.fopen libc.stdio.fread
#include <stdio.h>
#include <string.h>
int main(void) {
  FILE *f = fopen("t49_old.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("payload", 1, 7, f) != 7) return 2;
  if (fclose(f) != 0) return 3;
  /* renaming moves the file: the old name is gone, the new one has the data */
  if (rename("t49_old.dat", "t49_new.dat") != 0) return 4;
  if (fopen("t49_old.dat", "rb") != NULL) return 5;
  f = fopen("t49_new.dat", "rb");
  if (f == NULL) return 6;
  char buf[16];
  if (fread(buf, 1, 7, f) != 7) return 7;
  if (memcmp(buf, "payload", 7) != 0) return 8;
  if (fclose(f) != 0) return 9;
  /* renaming a nonexistent file fails */
  if (rename("t49_no_such.dat", "t49_x.dat") == 0) return 10;
  return 0;
}
