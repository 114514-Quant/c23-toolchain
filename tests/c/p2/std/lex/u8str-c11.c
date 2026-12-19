// FEATURES: lang.std.c11-mode lang.lex.char-prefix
// CFLAGS: -std=c11
// u8"…" UTF-8 string literals exist since C11 (not a C23-only form): they lex and
// behave like ordinary string literals in C11/C17, including inside macros.
#include <stdio.h>
#define S u8"hi"
int main(void) {
  printf("%s\n", u8"hi");
  printf("%s\n", S);
  printf("%d\n", (int)sizeof(u8"hi"));
  return 0;
}
