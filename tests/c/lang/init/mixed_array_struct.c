// FEATURES: lang.init.designated lang.init.struct
#include <stdio.h>
struct Pt { int x, y; };
struct Pt pts[4] = {{1, 2}, [2] = {5, 6}, [3].y = 8};
int main(void) {
  printf("%d %d %d %d\n", pts[0].x, pts[1].x, pts[2].y, pts[3].y);
  printf("%d %d\n", pts[3].x, pts[1].y);
  return 0;
}
