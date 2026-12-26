/* L3-DBG3-DIE (F1): C11 anonymous struct/union members must appear in the
   DWARF struct DIE as unnamed DW_TAG_member entries whose DW_AT_type is the
   anonymous record (gcc's layout), so gdb can resolve `o.i`, `o.a`, `o.b`.
   The anonymous struct nested inside the anonymous union exercises
   multi-level nesting. */
#include <stdio.h>
struct Outer {
  int kind;
  union { int i; struct { short a; short b; }; };
};
int main(void) {
  struct Outer o;
  o.kind = 1;
  o.i = 0x00030002;
  printf("%d %d %d\n", o.kind, o.a, o.b);
  return 0;
}
/* EXPECT: 1 2 3 */
