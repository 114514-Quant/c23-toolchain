// FEATURES: libc.stdio.setbuf libc.stdio.fwrite libc.stdio.fread
#include <stdio.h>
#include <string.h>
int main(void) {
  /* setbuf(f, buf) is setvbuf(f, buf, _IOFBF, BUFSIZ) */
  FILE *f = fopen("t52a.dat", "wb");
  if (f == NULL) return 1;
  static char mybuf[8192];
  setbuf(f, mybuf);
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  /* setbuf(f, NULL) makes the stream unbuffered */
  f = fopen("t52b.dat", "wb");
  if (f == NULL) return 4;
  setbuf(f, NULL);
  if (fwrite("def", 1, 3, f) != 3) return 5;
  if (fclose(f) != 0) return 6;
  const char *names[2] = {"t52a.dat", "t52b.dat"};
  const char *data[2] = {"abc", "def"};
  for (int i = 0; i < 2; i++) {
    f = fopen(names[i], "rb");
    if (f == NULL) return 7;
    char buf[8];
    if (fread(buf, 1, 3, f) != 3) return 8;
    if (memcmp(buf, data[i], 3) != 0) return 9;
    if (fclose(f) != 0) return 10;
  }
  return 0;
}
