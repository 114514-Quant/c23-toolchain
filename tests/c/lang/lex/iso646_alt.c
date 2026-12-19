// FEATURES: lang.lex.keywords
// ORACLE: any
#include <stdio.h>
#include <iso646.h>
int main(void) {
  int a = 5 bitand 3;      /* 5 & 3 */
  int b = 5 bitor 3;       /* 5 | 3 */
  int c = 5 xor 3;         /* 5 ^ 3 */
  int d = compl 0;         /* ~0 */
  int e = 6; e and_eq 3;   /* e &= 3 */
  int f = 6; f or_eq 3;    /* e |= 3 */
  int g = 6; g xor_eq 3;   /* e ^= 3 */
  printf("%d %d %d %d\n", a, b, c, d);
  printf("%d %d %d\n", e, f, g);
  printf("%d %d %d\n", 1 and 2, 1 or 0, not 0);
  printf("%d\n", 1 not_eq 2);
  return 0;
}
