// FEATURES: lang.decl.noreturn lang.decl.attr-std lang.stmt.return lang.stmt.if
// EXIT: 3
#include <stdio.h>
#include <stdlib.h>
_Noreturn void bail(int code) {
  printf("bailing %d\n", code);
  exit(code);
}
int maybe(int x) {
  if (x > 0) return x * 2;
  bail(-x);
}
int main(void) {
  printf("%d\n", maybe(5));
  maybe(-3);
  printf("unreachable\n");
  return 0;
}
