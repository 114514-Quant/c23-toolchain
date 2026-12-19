// FEATURES: lang.type.uac lang.type.float-arith lang.type.double-arith
// MODE: compile
// type rules for floating expressions (usual arithmetic conversions, sizes)
#include <stdio.h>

_Static_assert(_Generic(1.0f + 1, float: 1, double: 2, long double: 3, default: 0) == 1, "float+int is float");
_Static_assert(_Generic(1.0f + 1.0, float: 1, double: 2, long double: 3, default: 0) == 2, "float+double is double");
_Static_assert(_Generic(1.0 + 1.0L, float: 1, double: 2, long double: 3, default: 0) == 3, "double+long double is long double");
_Static_assert(_Generic(1.0f, float: 1, double: 2, default: 0) == 1, "1.0f is float");
_Static_assert(_Generic(1.0, float: 1, double: 2, default: 0) == 2, "1.0 is double");
_Static_assert(_Generic(1.0L, float: 1, double: 2, long double: 3, default: 0) == 3, "1.0L is long double");
_Static_assert(_Generic(1.0f + 1.0L, float: 1, double: 2, long double: 3, default: 0) == 3, "float+long double is long double");
_Static_assert(sizeof(float) == 4, "sizeof float");
_Static_assert(sizeof(double) == 8, "sizeof double");
_Static_assert(sizeof(long double) == 16, "sizeof long double");
_Static_assert(sizeof(1.0f + 1) == 4, "float+int has float size");
_Static_assert(sizeof(1.0f + 1.0) == 8, "float+double has double size");
_Static_assert(sizeof(1.0 + 1.0L) == 16, "double+long double has long double size");
_Static_assert(_Generic(3 + 1.5f, float: 1, double: 2, default: 0) == 1, "int+float is float");

int main(void) { return 0; }
