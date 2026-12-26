// FEATURES: lang.lex.identifiers
// ORACLE: any
// C23 6.4.2: identifiers are sequences of letters, digits and underscores
// starting with a letter or underscore; names are case-sensitive and
// distinct names denote distinct objects.
#include <stdio.h>
int _x = 1, x_ = 2, _1 = 3, a1b2 = 4, A = 5, a = 6;
int long_identifier_name_number_one_0001 = 7;
int long_identifier_name_number_one_0002 = 8;
int main(void) {
  int AbC = 9, abc = 10;
  printf("%d %d %d %d %d %d\n", _x, x_, _1, a1b2, A, a);
  printf("%d %d %d %d\n", long_identifier_name_number_one_0001,
         long_identifier_name_number_one_0002, AbC, abc);
  return 0;
}
