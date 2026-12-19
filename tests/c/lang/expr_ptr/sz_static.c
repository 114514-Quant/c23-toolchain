// FEATURES: lang.expr.sizeof lang.type.pointer-conv
// MODE: compile
#include <stddef.h>
_Static_assert(sizeof(int *) == 8, "ptr size");
_Static_assert(sizeof(void *) == 8, "void ptr size");
_Static_assert(sizeof(char *) == 8, "char ptr size");
_Static_assert(sizeof(double *) == 8, "double ptr size");
_Static_assert(sizeof(int) == 4, "int size");
_Static_assert(sizeof(long) == 8, "long size");
_Static_assert(sizeof(long double) == 16, "long double size");
struct S { int a; int b; };
_Static_assert(sizeof(struct S *) == 8, "struct ptr size");
int dummy;
_Static_assert(_Generic(&dummy, int *: 1, default: 0) == 1, "addr type");
int main(void) { return 0; }
