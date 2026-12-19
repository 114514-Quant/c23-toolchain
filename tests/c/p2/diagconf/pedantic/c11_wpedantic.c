// FEATURES: lang.diag.pedantic
// MODE: compile
// CFLAGS: -std=c11 -Wpedantic
// DIAG: warning: .* \[-Wpedantic\]
// -Wpedantic (without -Werror) only warns about the GNU extension.
int main(void) { return 0b101; }
