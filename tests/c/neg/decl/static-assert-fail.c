// FEATURES: lang.diag.static-assert
// MODE: compile-fail
// 6.7.11 - the constant expression of a static assertion shall be nonzero
_Static_assert(1 == 2, "one is not two");
