// FEATURES: lang.diag.static-assert
// MODE: compile-fail
// 6.7.11 - int is 4 bytes in this ABI, not 3
_Static_assert(sizeof(int) == 3, "int is 4 bytes");
