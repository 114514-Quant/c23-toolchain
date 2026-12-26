// FEATURES: lang.expr.const-expr lang.lex.char-const
// Character constants in integer constant expressions
#include <stdio.h>
int a['a' * 2];
int b['\n'];
int c['\x41'];
int d['\101'];
int e['z' - 'a'];
int main(void) {
  _Static_assert('A' == 65, "A");
  _Static_assert('\n' == 10, "nl");
  _Static_assert('\0' == 0, "nul");
  _Static_assert('\t' == 9, "tab");
  _Static_assert('a' + 1 == 'b', "ab");
  printf("%d %d %d\n", 'a', '\x41', '\101');
  printf("%zu\n", sizeof a / sizeof *a);
  return 0;
}
