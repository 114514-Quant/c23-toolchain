// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
#include <stdbool.h>
constexpr char C = 'A';
constexpr bool B = 2 > 1;
constexpr char Z = '\0';
int main(void) {
  printf("%c %d %d %d\n", C, B, C + 1, Z == 0);
  return 0;
}
