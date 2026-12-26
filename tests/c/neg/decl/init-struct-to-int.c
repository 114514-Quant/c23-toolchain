// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// 6.5.17.2 - a struct shall not initialize an int
struct S { int a; };
struct S s;
int x = s;
