// FEATURES: lang.gnu.attr-ctor lang.gnu.attribute
// MODE: compile
// Constructors/destructors run before/after main under gcc; the runtime effect is
// checked by the gcc re-validation, the clang oracle only checks acceptance here.
__attribute__((constructor)) static void ctor(void) { }
__attribute__((destructor)) static void dtor(void) { }
__attribute__((constructor(101))) static void ctor2(void) { }
int main(void) { return 0; }
