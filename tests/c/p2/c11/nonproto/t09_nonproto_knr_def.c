// FEATURES: lang.std.nonproto-decl lang.std.knr-def
// CFLAGS: -std=c11
// ORACLE: any
// The definition may use the old (K&R) form while callers only see the
// non-prototype declaration.
#include <stdio.h>
int scale();
int main(void) {
  printf("%d\n", scale(6, 7));
  return 0;
}
int scale(v, k) long v; int k; { return (int)(v * k); }

