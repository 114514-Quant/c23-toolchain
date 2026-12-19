// FEATURES: lang.decl.typedef lang.diag.redecl
// MODE: compile-fail
// ORACLE: clang
// C23 6.7p3: a typedef name may be redefined only with a declaration of the same type
typedef int A;
typedef double A; /* conflicting typedef redefinition */
int main(void) { return 0; }
