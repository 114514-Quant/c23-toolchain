// FEATURES: lang.decl.array-declarator
// MODE: compile-fail
// ORACLE: any
/* C23 6.7.6.2: a constant array size shall be greater than zero */
int a[-1];
