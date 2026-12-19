// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.7.11 - a designator shall name a member of the initialized object
struct S { int a; };
struct S s = { .b = 1 };
