// FEATURES: lang.gnu.attr-unused lang.gnu.attribute
// MODE: run
#include <stdio.h>

__attribute__((used)) static int hidden = 11;
__attribute__((used)) static int hidden_fn(int x) { return x + 1; }

int main(void) {
  printf("%d\n", hidden);
  printf("%d\n", hidden_fn(9));
  return 0;
}
