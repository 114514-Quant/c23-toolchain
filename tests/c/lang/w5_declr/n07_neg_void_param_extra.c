// FEATURES: lang.decl.function-declarator
// MODE: compile-fail
// ORACLE: any
/* C23 6.7.6.3: the special void parameter shall be the only parameter */
int f(void, int);
