// FEATURES: lang.decl.storage-static
// MODE: compile-fail
// ORACLE: clang
// C23 6.7p4: at most one storage-class specifier may be given in a declaration
static extern int x; /* constraint violation: two storage-class specifiers */
int main(void) { return 0; }
