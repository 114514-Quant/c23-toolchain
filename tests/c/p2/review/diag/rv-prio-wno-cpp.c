// FEATURES: pp.warning lang.diag.wno
// MODE: compile
// CFLAGS: -Wno-cpp
// NODIAG: warning:
// NODIAG: error:
#warning "silenced"
int main(void) { return 0; }
