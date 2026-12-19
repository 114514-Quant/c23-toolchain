// FEATURES: lang.decl.enum lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
int f(void);
enum E { A = f() }; /* 6.7.2.2p2: enumerator value shall be an integer constant expression */
int f(void) { return 1; }
int main(void) { return 0; }
