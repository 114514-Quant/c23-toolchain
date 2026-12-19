// FEATURES: lang.decl.flex-array lang.diag.syntax
// MODE: compile-fail
// ORACLE: any
union U { int n; char d[]; }; /* 6.7.2.1: a flexible array member is only allowed in a struct */
int main(void) { return 0; }
