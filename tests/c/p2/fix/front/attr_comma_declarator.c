// FEATURES: lang.decl.attributes
// A GNU attribute before a later declarator in a comma list appertains to
// that declarator (`int x, __attribute__((unused)) y;`), as in GCC 13.
// MODE: compile
int x, __attribute__((unused)) y;
int main(void) { return x + y; }
