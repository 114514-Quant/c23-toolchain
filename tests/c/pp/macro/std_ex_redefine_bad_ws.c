// ORACLE: none
// FEATURES: pp.std-examples pp.redefine
// MODE: compile-fail
// C23 6.10.4.5 EXAMPLE 6 (invalid part): redefinition with different
// white-space separation is a constraint violation.
#define OBJ_LIKE (1-1)
#define OBJ_LIKE (1 -1)
int main(void) { return 0; }
