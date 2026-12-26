// FEATURES: pp.warning lang.diag.werror
// MODE: compile-fail
// CFLAGS: -Werror
// DIAG: error: .* \[-Werror=cpp\]
// -Werror turns the #warning into an error.
#warning "now an error"
int main(void) { return 0; }
