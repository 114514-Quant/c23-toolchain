// FEATURES: lang.type.bitint lang.expr.generic lang.decl.static-assert
// MODE: compile
// ORACLE: clang
// _Generic distinguishes every _BitInt(N) type from the standard integer
// types and from other widths.
_Static_assert(_Generic((_BitInt(13))0, _BitInt(13): 1, default: 0), "");
_Static_assert(_Generic((unsigned _BitInt(13))0, unsigned _BitInt(13): 1, default: 0), "");
_Static_assert(_Generic((_BitInt(13))0, int: 2, long long: 3, unsigned _BitInt(14): 4, default: 1), "");
_Static_assert(_Generic((unsigned _BitInt(64))0, unsigned long long: 2, default: 1), "");
_Static_assert(_Generic(1wb, _BitInt(2): 1, default: 0), "");
_Static_assert(_Generic(1uwb, unsigned _BitInt(1): 1, default: 0), "");
_Static_assert(_Generic((_BitInt(33))0, _BitInt(32): 2, _BitInt(64): 3, default: 1), "");

int main(void) { return 0; }
