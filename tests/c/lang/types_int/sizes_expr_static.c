// FEATURES: lang.type.int-sizes
// MODE: compile
/* sizeof of expressions: character constants and unsuffixed decimal
   constants have type int */
_Static_assert(sizeof('a') == sizeof(int), "char constant is int");
_Static_assert(sizeof(1) == sizeof(int), "int literal");
_Static_assert(sizeof(1L) == 8, "long literal");
_Static_assert(sizeof(1LL) == 8, "long long literal");
_Static_assert(sizeof(1U) == 4, "unsigned literal");
_Static_assert(sizeof(1UL) == 8, "unsigned long literal");
_Static_assert(sizeof(1ULL) == 8, "unsigned long long literal");
_Static_assert(sizeof(1 + 1) == 4, "int + int");
_Static_assert(sizeof(1 + 1L) == 8, "int + long");
_Static_assert(sizeof(1 + 1u) == 4, "int + unsigned");
_Static_assert(sizeof(1u + 1L) == 8, "unsigned + long");
_Static_assert(sizeof(1u + 1) == 4, "unsigned + int");

int main(void) { return 0; }
