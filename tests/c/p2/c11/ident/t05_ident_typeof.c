// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// typeof is an ordinary identifier in strict C11 (it is a keyword only in
// the GNU dialects and in C23).
#include <stdio.h>
int typeof = 9;
int main(void) {
  printf("%d\n", typeof);
  return 0;
}

