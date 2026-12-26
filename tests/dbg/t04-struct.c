/* L3-DBG2-CG: nested structs with member offsets. */
#include <stdio.h>
struct Inner { int x; int y; };
struct Outer { struct Inner in; int tag; char name[4]; };
int main(void) {
  struct Outer o = {{1, 2}, 3, "ok"};
  struct Inner *ip = &o.in;
  printf("%d %d %c %s\n", o.in.x + ip->y, o.tag, o.name[1], o.name);
  return 0;
}
/* EXPECT: 3 3 k ok */
