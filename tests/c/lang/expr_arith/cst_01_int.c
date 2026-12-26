// FEATURES: lang.expr.cast
// ORACLE: any
#include <stdio.h>
#include <stdbool.h>
int main(void) {
  /* truncation to smaller signed type (value defined here: char signed 8-bit) */
  int big = 321;
  printf("%d\n", (char)big);          /* 65 */
  printf("%d\n", (short)big);         /* 321 */
  /* sign extension */
  char c = -1;
  printf("%d\n", (int)c);            /* -1 */
  long l = -1;
  printf("%ld\n", (long)(unsigned char)c);  /* 255 */
  /* unsigned conversions */
  printf("%u\n", (unsigned)-1);
  printf("%lu\n", (unsigned long)-2);
  printf("%d\n", (int)4294967295u);  /* -1 */
  /* cast to bool */
  printf("%d\n", (bool)3);
  printf("%d\n", (bool)0);
  printf("%d\n", (bool)0.0);
  /* cast in sizeof: cast operand is not evaluated */
  int x = 0;
  printf("%d\n", (int)sizeof((x = 5), 0));  /* x still 0 */
  printf("%d\n", x);
  return 0;
}
