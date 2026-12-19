// FEATURES: lang.decl.tag-redecl-c23 lang.diag.redecl
// MODE: compile-fail
// ORACLE: gcc
struct P { int x; };
struct P { int y; }; /* incompatible redefinition */
int main(void) { return 0; }
