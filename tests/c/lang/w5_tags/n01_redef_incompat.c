// FEATURES: lang.decl.tag-redecl-c23 lang.diag.redecl
// MODE: compile-fail
// ORACLE: any
struct P { int x; };
struct P { long x; }; /* 6.7.2.3: incompatible redefinition of the tag */
int main(void) { return 0; }
