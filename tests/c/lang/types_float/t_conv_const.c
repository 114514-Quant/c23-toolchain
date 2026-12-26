// FEATURES: lang.type.float-conv
// MODE: compile
// floating<->integer conversions in constant expressions
#include <stdio.h>

_Static_assert((int)3.9 == 3, "truncation toward zero");
_Static_assert((int)0.5f == 0, "float to int");
_Static_assert((char)65.9 == 'A', "float to char");
_Static_assert((unsigned)3.9f == 3, "float to unsigned");
_Static_assert((long long)1e18 == 1000000000000000000LL, "double to long long");
_Static_assert((int)2.5L == 2, "long double to int");
_Static_assert((int)1.5 == 1, "double to int");
_Static_assert(1 ? 1 : (int)0.0, "conditional with float constant");

int main(void) { return 0; }
