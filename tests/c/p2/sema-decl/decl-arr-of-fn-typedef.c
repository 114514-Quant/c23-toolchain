// FEATURES: lang.decl.array-declarator lang.decl.typedef
// MODE: compile-fail
// ORACLE: any
// An array of a function typedef is still an array of function type.
typedef int F(int);
F a[3];
