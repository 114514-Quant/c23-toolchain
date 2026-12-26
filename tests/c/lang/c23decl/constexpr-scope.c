// FEATURES: lang.decl.constexpr
// MODE: run
// ORACLE: gcc
#include <stdio.h>
constexpr int SIZE = 4;
int table[SIZE] = {1, 2, 3, 4};
int main(void) {
  int sum = 0;
  switch (2) {
    case SIZE - 2: sum = 1; break;
    case SIZE: sum = 2; break;
    default: sum = 3;
  }
  for (int i = 0; i < SIZE; i++) sum += table[i];
  printf("%d\n", sum);
  return 0;
}
