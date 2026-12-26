// FEATURES: lang.init.struct lang.init.string-array
#include <stdio.h>
#include <string.h>
struct Buf { int n; char data[8]; };
struct Named { const char *name; int id; };
int main(void) {
  struct Buf b1 = {3, {'a', 'b', 'c'}};
  struct Buf b2 = {2, "hi"};
  struct Named n1 = {"alpha", 1};
  struct Named tab[2] = {{"beta", 2}, {"gamma", 3}};
  printf("%d %c%c%c %d\n", b1.n, b1.data[0], b1.data[1], b1.data[2], b1.data[7]);
  printf("%d %s %d\n", b2.n, b2.data, b2.data[2]);
  printf("%s %d %s %d\n", n1.name, n1.id, tab[0].name, tab[0].id);
  return 0;
}
