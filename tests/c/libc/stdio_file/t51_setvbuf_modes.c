// FEATURES: libc.stdio.setvbuf libc.stdio._IONBF libc.stdio._IOFBF libc.stdio.BUFSIZ libc.stdio.fwrite libc.stdio.fread
#include <stdio.h>
#include <string.h>
int main(void) {
  /* unbuffered stream */
  FILE *f = fopen("t51a.dat", "wb");
  if (f == NULL) return 1;
  if (setvbuf(f, NULL, _IONBF, 0) != 0) return 2;
  if (fwrite("abc", 1, 3, f) != 3) return 3;
  if (fclose(f) != 0) return 4;
  /* fully buffered with a library-allocated buffer */
  f = fopen("t51b.dat", "wb");
  if (f == NULL) return 5;
  if (setvbuf(f, NULL, _IOFBF, BUFSIZ) != 0) return 6;
  if (fwrite("def", 1, 3, f) != 3) return 7;
  if (fclose(f) != 0) return 8;
  /* fully buffered with a caller-provided buffer */
  f = fopen("t51c.dat", "wb");
  if (f == NULL) return 9;
  static char mybuf[512];
  if (setvbuf(f, mybuf, _IOFBF, sizeof mybuf) != 0) return 10;
  if (fwrite("ghi", 1, 3, f) != 3) return 11;
  if (fclose(f) != 0) return 12;
  /* all three files must hold exactly what was written */
  const char *names[3] = {"t51a.dat", "t51b.dat", "t51c.dat"};
  const char *data[3] = {"abc", "def", "ghi"};
  for (int i = 0; i < 3; i++) {
    f = fopen(names[i], "rb");
    if (f == NULL) return 13;
    char buf[8];
    if (fread(buf, 1, 3, f) != 3) return 14;
    if (memcmp(buf, data[i], 3) != 0) return 15;
    if (fgetc(f) != EOF) return 16;
    if (fclose(f) != 0) return 17;
  }
  return 0;
}
