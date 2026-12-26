// FEATURES: lang.decl.enum lang.decl.typedef lang.decl.tag-scope
// MODE: run
// ORACLE: any
// typedef'd enums, tags with typedef aliases, and block-scope enum
// declarations with shadowing.
#include <stdio.h>

typedef enum { MODE_OFF, MODE_ON = 3 } Mode;

enum Tag { T_A = -1, T_B };
typedef enum Tag TagAlias;

int main(void) {
  Mode m = MODE_ON;
  printf("%d %d\n", m, m == 3);
  TagAlias t = T_A;
  printf("%d %d\n", t, t + 1);   // -1 0
  {
    enum Local { L_A = 7, L_B = 8 };
    printf("%d %d\n", L_A, L_B);
  }
  printf("%d\n", T_B);           // outer enum still visible: 0
  return 0;
}
