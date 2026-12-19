// FEATURES: lang.gnu.attr-unused lang.gnu.attribute
// MODE: run
#include <stdio.h>
__attribute__((used)) static int kept = 30;
__attribute__((used)) static int keepfn(void) { return 12; }
int main(void) {
  printf("%d %d\n", kept, keepfn());
  return 0;
}
