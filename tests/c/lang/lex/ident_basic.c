// FEATURES: lang.lex.identifiers
// ORACLE: any
#include <stdio.h>
int main(void) {
  int _x1 = 1;
  int a_very_long_identifier_name_0123456789 = 2;
  int x____y = 3;
  int _ = 4;
  int __ = 5;
  printf("%d %d %d\n", _x1, a_very_long_identifier_name_0123456789, x____y);
  printf("%d %d\n", _, __);
  return 0;
}
