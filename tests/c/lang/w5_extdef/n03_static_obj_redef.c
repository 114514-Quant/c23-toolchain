// FEATURES: lang.diag.redecl lang.decl.storage-static
// MODE: compile-fail
// ORACLE: clang
// Redefinition of a static object (C23 6.9p2, 6.7p3).
static int x = 1;
static int x = 2;
