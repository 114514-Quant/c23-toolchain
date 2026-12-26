// FEATURES: libc.wchar.fwide
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.31.3.5: fwide sets the orientation of a stream that has none and
 * never changes it; the return value is positive for wide, negative for
 * byte and zero for no orientation.  Each check uses a fresh stream. */
#include <stdio.h>
#include <wchar.h>
int main(void) {
  FILE *a = tmpfile();
  FILE *b = tmpfile();
  FILE *c = tmpfile();
  if (a == NULL || b == NULL || c == NULL) return 1;
  if (fwide(a, 0) != 0) return 1; /* no orientation yet */
  if (fwide(a, 1) <= 0) return 2; /* set wide */
  if (fwide(b, 0) != 0) return 3;
  if (fwide(b, -1) >= 0) return 4; /* set byte */
  if (fwide(c, 0) != 0) return 5;
  fclose(a);
  fclose(b);
  fclose(c);
  printf("ok\n");
  return 0;
}
