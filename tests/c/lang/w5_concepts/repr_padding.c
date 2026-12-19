// FEATURES: lang.expr.sizeof
// MODE: run
// 6.2.6.1p2 - struct members are laid out in declaration order; padding may
// exist, so sizeof is at least the sum of the member sizes
#include <stdio.h>
struct s1 { char c; int i; };
struct s2 { char a; char b; };
int main(void) {
  printf("%d %d %d\n", sizeof(struct s1) >= 5, sizeof(struct s2) == 2,
         sizeof(struct s1) >= sizeof(int) + 1);
  return 0;
}
