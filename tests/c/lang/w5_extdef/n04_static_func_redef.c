// FEATURES: lang.diag.redecl lang.decl.storage-static
// MODE: compile-fail
// ORACLE: clang
// Redefinition of a static function (C23 6.9p4).
static int f(void) { return 1; }
static int f(void) { return 2; }
