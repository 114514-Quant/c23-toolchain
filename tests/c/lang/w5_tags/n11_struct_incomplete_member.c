// FEATURES: lang.decl.struct lang.diag.incomplete-type
// MODE: compile-fail
// ORACLE: any
struct A;
struct S { struct A a; }; /* 6.7.2.1p7: member shall have a complete type */
int main(void) { return 0; }
