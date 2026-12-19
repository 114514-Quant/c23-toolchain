// FEATURES: lang.decl.static-assert lang.expr.const-expr
// _Static_assert over folded boolean operator chains
_Static_assert((1 && 1) == 1, "and");
_Static_assert((1 || 0) == 1, "or");
_Static_assert(!0 == 1, "not");
_Static_assert(!5 == 0, "not5");
_Static_assert((3 > 2) == 1, "gt");
_Static_assert((2 >= 3) == 0, "ge");
_Static_assert((4 != 4) == 0, "ne");
_Static_assert((1 || 0) && (0 || 1), "mix");
_Static_assert((1 && 0) == 0, "and0");
int main(void) { return 0; }
// EXIT: 0
