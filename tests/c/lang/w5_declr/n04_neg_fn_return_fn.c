// FEATURES: lang.decl.function-declarator
// MODE: compile-fail
// ORACLE: any
/* C23 6.7.6.3: a function declarator shall not have a function return type */
int f(void)(void);
