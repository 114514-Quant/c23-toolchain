// FEATURES: pp.warning lang.diag.werror
// MODE: compile-fail
// CFLAGS: -Werror=cpp
// DIAG: error: .* \[-Werror=cpp\]
// -Werror=cpp turns only the #warning into an error.
#warning "now an error"
int main(void) { return 0; }
