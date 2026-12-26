// cp09: a non-constant constructor / destructor priority argument is an error.
// FEATURES: lang.gnu.attr-ctor lang.diag.syntax
// MODE: compile-fail
// ORACLE: none
// DIAG: constructor priorities must be integers
// DIAG: destructor priorities must be integers
extern int x;
__attribute__((constructor(x))) static void a(void) {}
__attribute__((destructor(x))) static void b(void) {}
int main(void) { return 0; }
