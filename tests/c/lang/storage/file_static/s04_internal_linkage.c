// FEATURES: lang.decl.storage-static
// File-scope `static` gives internal linkage; the object still persists.
#include <stdio.h>
static int hidden = 5;
static int twice(void) { hidden *= 2; return hidden; }
int *hidden_addr(void) { return &hidden; }
int main(void) {
  printf("%d\n", hidden);
  printf("%d\n", twice());
  printf("%d\n", twice());
  *hidden_addr() = 100;
  printf("%d\n", hidden);
  return 0;
}
