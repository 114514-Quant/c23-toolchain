// FEATURES: lang.lex.digraphs
// ORACLE: any
#include <stdio.h>
int main(void) {
  int arr<:3:> = {10, 20, 30};
  printf("%d %d\n", arr<:0:>, arr<:2:>);
  int x = arr<:1:> + 5;
  printf("%d\n", x);
  return 0;
}
