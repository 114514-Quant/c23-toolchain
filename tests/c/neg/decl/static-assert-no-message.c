// FEATURES: lang.diag.static-assert
// MODE: compile-fail
// 6.7.11 - failing static assertion without a message (C23 form)
_Static_assert(1 == 2);
