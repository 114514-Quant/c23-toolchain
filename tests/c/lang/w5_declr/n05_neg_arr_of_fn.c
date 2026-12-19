// FEATURES: lang.decl.array-declarator
// MODE: compile-fail
// ORACLE: any
/* C23 6.7.6.2: an array element type shall not be a function type */
int f[3](void);
