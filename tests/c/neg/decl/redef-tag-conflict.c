// FEATURES: lang.diag.redecl
// MODE: compile-fail
// 6.7.3.2 - redefinition of a tag with a different member list
struct S { int a; };
struct S { int b; };
