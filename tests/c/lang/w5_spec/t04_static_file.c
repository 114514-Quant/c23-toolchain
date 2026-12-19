// FEATURES: lang.decl.storage-static
// file-scope static objects have internal linkage and zero-initialization
#include <stdio.h>
static int counter;
static int bump(void) { return ++counter; }
int main(void) {
  printf("%d\n", counter);
  bump();
  bump();
  printf("%d\n", counter);
  return 0;
}
