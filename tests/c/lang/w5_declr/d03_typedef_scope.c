// FEATURES: lang.decl.typedef
// ORACLE: any
#include <stdio.h>
typedef int T;
int main(void) {
  T a = 1;
  {
    typedef char T;
    T b = 'A';
    printf("%d %d\n", (int)sizeof(T), b);
  }
  printf("%d\n", (int)sizeof(T));
  return 0;
}
