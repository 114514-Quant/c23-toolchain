// FEATURES: lang.decl.storage-extern
// A block-scope extern declaration refers to the file-scope object.
#include <stdio.h>
int g = 7;
int getg(void) { extern int g; return g; }
int main(void) {
  printf("%d\n", getg());
  g = 9;
  printf("%d\n", getg());
  return 0;
}
