// FEATURES: lang.decl.attributes lang.decl.attr-std
// MODE: run
// ORACLE: any
#include <stdio.h>
int main(void) {
  [[maybe_unused]] int unused_var = 5;
  int used = 1;
  for (int i = 0; i < 3; i++) {
    [[maybe_unused]] int loop_var = i;
    used += i;
  }
  printf("%d\n", used);
  return 0;
}
