// FEATURES: lang.decl.flex-array lang.diag.syntax
// MODE: compile-fail
// ORACLE: any
struct S { int d[]; }; /* 6.7.2.1: the FAM shall not be the only member */
int main(void) { return 0; }
