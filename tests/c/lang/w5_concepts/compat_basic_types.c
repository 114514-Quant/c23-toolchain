// FEATURES: lang.type.compat
// MODE: run
// 6.2.5 + 6.2.7 - signed/signed int are the same type; char is distinct
// from signed char and unsigned char
#include <stdio.h>
int main(void) {
  int a = 0;
  long b = 0;
  unsigned u = 0;
  char c = 0;
  int same_int = _Generic(a, int: 1, default: 0);
  int same_long = _Generic(b, long: 1, default: 0);
  int same_uns = _Generic(u, unsigned: 1, default: 0);
  int char_distinct = _Generic(c, char: 1, signed char: 0, unsigned char: 0, default: 0);
  printf("%d %d %d %d\n", same_int, same_long, same_uns, char_distinct);
  return (same_int && same_long && same_uns && char_distinct) ? 0 : 1;
}
