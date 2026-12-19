// FEATURES: lang.decl.function-declarator
// MODE: compile-fail
// ORACLE: any
/* C23 6.7.6.3: a function declarator shall not have an array return type */
int f(void)[3];
