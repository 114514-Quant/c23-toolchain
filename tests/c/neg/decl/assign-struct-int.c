// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// 6.5.17.2 - an int shall not be assigned to a struct
struct S { int a; };
void g(void) { struct S s; s = 1; }
