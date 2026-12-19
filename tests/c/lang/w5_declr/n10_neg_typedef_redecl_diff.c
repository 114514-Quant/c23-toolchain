// FEATURES: lang.decl.typedef
// MODE: compile-fail
// ORACLE: any
/* C23 6.7.8: a typedef name shall not be redefined to a different type */
typedef int T;
typedef double T;
