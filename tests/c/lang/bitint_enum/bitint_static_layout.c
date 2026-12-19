// FEATURES: lang.type.bitint lang.decl.static-assert
// MODE: compile
// ORACLE: clang
// Type-rule checks for _BitInt sizes and ranges, verified at compile time.
_Static_assert(sizeof(_BitInt(2)) == 1, "2-bit fits in a byte");
_Static_assert(sizeof(_BitInt(8)) == 1, "8-bit fits in a byte");
_Static_assert(sizeof(_BitInt(9)) == 2, "9-bit needs two bytes");
_Static_assert(sizeof(_BitInt(16)) == 2, "16-bit fits in two bytes");
_Static_assert(sizeof(_BitInt(17)) == 4, "17-bit needs four bytes");
_Static_assert(sizeof(_BitInt(32)) == 4, "32-bit fits in four bytes");
_Static_assert(sizeof(_BitInt(33)) == 8, "33-bit needs eight bytes");
_Static_assert(sizeof(_BitInt(64)) == 8, "64-bit fits in eight bytes");
_Static_assert(sizeof(unsigned _BitInt(1)) == 1, "1-bit unsigned fits in a byte");
_Static_assert(sizeof(unsigned _BitInt(33)) == 8, "33-bit unsigned needs eight bytes");
_Static_assert(_Alignof(_BitInt(9)) == 2, "alignment follows size");
_Static_assert(_Alignof(_BitInt(33)) == 8, "alignment follows size");

int main(void) { return 0; }
