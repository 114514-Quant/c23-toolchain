// FEATURES: lang.decl.struct lang.diag.redecl
// MODE: compile-fail
struct S { int x; long x; }; /* 6.7.2.1p8: member names shall be unique */
int main(void) { return 0; }
