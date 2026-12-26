// FEATURES: lang.decl.storage-static lang.init.static-address
// MODE: compile-fail
// C23 6.6p9: an address constant shall designate an object of static storage duration
void f(void) { int l = 1; static int *p = &l; }
