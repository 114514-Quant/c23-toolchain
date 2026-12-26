// FEATURES: lang.diag.static-assert
// MODE: compile-fail
// C23 6.7.1: a static assertion whose integer constant expression is false
_Static_assert(1 == 2, "one is not two");
