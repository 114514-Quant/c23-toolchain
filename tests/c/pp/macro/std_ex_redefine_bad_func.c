// ORACLE: none
// FEATURES: pp.std-examples pp.redefine
// MODE: compile-fail
// C23 6.10.4.5 EXAMPLE 6 (invalid part): redefinition with a different
// parameter spelling / usage is a constraint violation.
#define FUNC_LIKE(a) ( a )
#define FUNC_LIKE(b) ( b )
int main(void) { return 0; }
