// FEATURES: lang.gnu.attribute lang.gnu.attr-misc
// MODE: run
#include <stdio.h>
enum __attribute__((deprecated)) D { DA __attribute__((deprecated)), DB = 5, DC };
int main(void) {
  printf("%d %d %d\n", DA, DB, DC);
  return 0;
}
