/* L3-DBG3-TYPEDEF2: -g emits DW_TAG_typedef DIEs for the typedef names a
   declaration spells, and points the DW_AT_type of objects, parameters,
   members and return types declared through a typedef name at them —
   `gdb whatis` then reports the typedef name and `ptype` expands it, as
   with gcc.  This file exercises: a plain typedef, a typedef-of-typedef
   chain, an anonymous-struct typedef, a function-pointer typedef, a
   const-qualified use, a global declared through a typedef, a function
   whose return type AND parameter are spelled with a typedef name, and
   record members declared through typedefs. */
#include <stdio.h>
typedef unsigned long my_size;
typedef my_size my_off;               /* typedef-of-typedef chain */
typedef struct { int x; int y; } Pt;  /* anonymous struct typedef */
typedef int (*op_t)(int);             /* function-pointer typedef */
typedef const unsigned long c_size;   /* const-qualified typedef */

my_size gsize;                        /* global via typedef */
c_size gconst = 8;                    /* global via a const typedef */

int inc(int v) { return v + 1; }

my_size twice(my_size v) { return v * 2; }  /* return + param via typedef */

struct Rec { my_size sz; Pt p; };     /* members via typedefs */

int main(void) {
  my_size s = 5;
  my_off o = 7;
  Pt p = { 2, 3 };
  op_t f = &inc;
  struct Rec r = { 9, { 4, 6 } };
  printf("%lu %lu %d %d %d %lu %lu %lu\n",
         s, o, p.x, p.y, f(4), twice(s), r.sz, gsize + gconst);
  return 0;
}
/* EXPECT: 5 7 2 3 5 10 9 8 */
