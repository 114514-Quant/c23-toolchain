// FEATURES: lang.decl.enum lang.diag.redecl
// MODE: compile-fail
// ORACLE: any
enum E { A, A }; /* 6.7.2.2: duplicate enumerator identifier */
int main(void) { return 0; }
