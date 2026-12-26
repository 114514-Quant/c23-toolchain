// FEATURES: lang.diag.redecl
// MODE: compile-fail
// C23 6.7p3: a declaration with no declarator and no tag declares nothing.
int;
int main(void) { return 0; }
