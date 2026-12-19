// FEATURES: lang.expr.assign lang.decl.struct lang.init.struct
// ORACLE: any
#include <stdio.h>
/* struct assignment copies the whole object; copies are independent */
struct Inner { int a; int b; };
struct Outer { int x; struct Inner in; char tag; };

int main(void) {
  struct Outer o1 = { 1, { 2, 3 }, 'A' };
  struct Outer o2;
  o2 = o1;              /* whole-struct assignment */
  o2.in.a = 20;         /* must not affect o1 */
  o2.tag = 'B';
  struct Outer o3 = o2; /* initialization copies too */
  o3.in.b = 30;
  printf("%d %d %d %c\n", o1.x, o1.in.a, o1.in.b, o1.tag);
  printf("%d %d %d %c\n", o2.x, o2.in.a, o2.in.b, o2.tag);
  printf("%d %d %d %c\n", o3.x, o3.in.a, o3.in.b, o3.tag);
  return 0;
}
