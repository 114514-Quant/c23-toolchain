// FEATURES: lang.init.static-address lang.type.qualifiers
#include <stdio.h>
static const int table[] = {5, 6, 7};
static const int *const pt = &table[1];
static const char *const msg = "const";
int main(void) {
  printf("%d %d %s\n", table[0], *pt, msg);
  printf("%d\n", pt[1]);
  return 0;
}
