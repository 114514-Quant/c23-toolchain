// FEATURES: lang.diag.multi-error lang.diag.redecl lang.diag.undeclared lang.diag.type-mismatch
// MODE: compile-fail
// DIAG: error: redefinition of 'x'
// DIAG: error: .*undeclared
// DIAG: error: (unknown type name|expected declaration specifiers)
// Three independent semantic errors: redefinition, undeclared identifier
// and unknown type name are all reported in one compile.
int x = 1;
int x = 2;
int y = undeclared_b;
unknown_type_t g;
