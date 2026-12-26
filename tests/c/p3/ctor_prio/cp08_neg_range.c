// cp08: out-of-range constructor / destructor priorities are errors (GCC
// accepts 0..65535; the argument must be an integer constant expression).
// FEATURES: lang.gnu.attr-ctor lang.diag.syntax
// MODE: compile-fail
// ORACLE: none
// DIAG: constructor priorities must be integers from 0 to 65535
// DIAG: destructor priorities must be integers from 0 to 65535
__attribute__((constructor(70000))) static void a(void) {}
__attribute__((destructor(-1))) static void b(void) {}
int main(void) { return 0; }
