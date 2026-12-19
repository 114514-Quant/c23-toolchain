// FEATURES: lang.diag.redecl lang.decl.storage-extern
// MODE: compile-fail
// ORACLE: clang
// extern int x = 2; is a definition; x is already defined (C23 6.9p2).
int x = 1;
extern int x = 2;
