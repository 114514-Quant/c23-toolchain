// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// bool/true/false as enumeration constants and as a label name.
#include <stdio.h>
enum E { bool, true, false };
int main(void) {
  enum E e = true;
  printf("%d %d %d\n", bool, true, false);
  goto true;
true:
  printf("label %d\n", (int)e);
  return 0;
}

