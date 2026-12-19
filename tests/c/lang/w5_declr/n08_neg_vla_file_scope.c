// FEATURES: lang.decl.vla
// MODE: compile-fail
// ORACLE: any
/* C23 6.7.6.2: a VLA declaration is only allowed at block scope */
int n = 5;
int a[n];
