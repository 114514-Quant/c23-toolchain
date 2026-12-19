// FEATURES: lang.expr.offsetof lang.decl.struct lang.expr.sizeof lang.stmt.for
// ORACLE: any
#include <stdio.h>
/* offsetof with array subscripts and nested member designators */
#include <stddef.h>

struct Row { char name[8]; int cells[4]; };
struct Grid { struct Row rows[3]; int w; };

int main(void) {
  _Static_assert(offsetof(struct Row, name) == 0, "name");
  _Static_assert(offsetof(struct Row, name[3]) == 3, "name[3]");
  _Static_assert(offsetof(struct Row, cells) == 8, "cells");
  _Static_assert(offsetof(struct Row, cells[2]) == 16, "cells[2]");
  _Static_assert(offsetof(struct Grid, rows) == 0, "rows");
  _Static_assert(offsetof(struct Grid, rows[1]) == 24, "rows[1]");
  _Static_assert(offsetof(struct Grid, rows[2].cells[1]) == 60, "r2c1");
  _Static_assert(offsetof(struct Grid, w) == 72, "w");
  _Static_assert(sizeof(struct Grid) == 76, "size");
  struct Grid g;
  g.w = 3;
  for (int i = 0; i < 3; i++) g.rows[i].cells[0] = i;
  printf("%d %d %d %d\n", g.w, g.rows[0].cells[0], g.rows[1].cells[0], g.rows[2].cells[0]);
  return 0;
}
