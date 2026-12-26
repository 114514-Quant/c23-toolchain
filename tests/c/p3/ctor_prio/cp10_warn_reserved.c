// cp10: priorities 0..100 are reserved for the implementation — accepted, but
// warned (GCC's -Wprio-ctor-dtor, on by default).
// FEATURES: lang.gnu.attribute lang.diag.warning
// MODE: compile
// DIAG: constructor priorities from 0 to 100 are reserved for the implementation
// DIAG: destructor priorities from 0 to 100 are reserved for the implementation
__attribute__((constructor(50))) static void a(void) {}
__attribute__((destructor(100))) static void b(void) {}
int main(void) { return 0; }
