// FEATURES: lang.stmt.while lang.stmt.do
// MODE: run
#include <stdio.h>
int main(void) {
  /* loops over a string with pointer conditions */
  const char *s = "abc";
  int n = 0;
  while (*s) {
    n++;
    s++;
  }
  printf("n=%d\n", n);

  /* do-while scanning backwards */
  const char *t = "xyxy";
  const char *p = t + 3;
  int last = -1;
  do {
    if (*p == 'y')
      last = (int)(p - t);
    p--;
  } while (p >= t);
  printf("last=%d\n", last);

  /* while with a comma-expression condition */
  int i = 0, j = 3;
  while (i++, j--) {
    printf("%d%d ", i, j);
  }
  printf("\n");
  return 0;
}
