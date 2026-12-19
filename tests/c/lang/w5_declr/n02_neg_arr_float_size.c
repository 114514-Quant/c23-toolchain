// FEATURES: lang.decl.array-declarator
// MODE: compile-fail
// ORACLE: any
/* C23 6.7.6.2: the array size expression shall have integer type */
int a[1.5];
