// FEATURES: lang.init.zero-fill lang.decl.storage-static
// ORACLE: any
#include <stdio.h>
struct P { int x, y; };
static int sa[4];
static int sb[4] = {1};
static struct P sp;
static struct P sp2 = {7};
int main(void) {
  int la[3] = {5};
  struct P lp = {9};
  for (int i = 0; i < 4; i++) printf("%d %d ", sa[i], sb[i]);
  printf("\n");
  printf("%d %d %d %d\n", sp.x, sp.y, sp2.x, sp2.y);
  for (int i = 0; i < 3; i++) printf("%d ", la[i]);
  printf("\n");
  printf("%d %d\n", lp.x, lp.y);
  return 0;
}
