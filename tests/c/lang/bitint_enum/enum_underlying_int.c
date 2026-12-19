// FEATURES: lang.type.enum-underlying lang.decl.enum
// MODE: run
// ORACLE: any
// An enum without a fixed underlying type can hold every int value; its
// enumerators are int constants usable in constant expressions.
#include <stdio.h>

enum E { A = -1, B = 0, C = 2147483647 };

int arr[C == 2147483647 ? 3 : 1];

int main(void) {
  printf("%d %d %d\n", A, B, C);
  printf("%d\n", _Generic(A, int: 1, default: 0));
  printf("%d\n", (int)sizeof(A + 0));
  printf("%d\n", A + C);        // 2147483646
  enum E e = C;
  printf("%d %d\n", e == C, e - 1);
  printf("%d\n", (int)(sizeof(arr) / sizeof(arr[0])));  // 3
  return 0;
}
