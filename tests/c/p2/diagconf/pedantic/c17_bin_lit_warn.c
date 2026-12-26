// FEATURES: lang.diag.pedantic lang.std.pedantic-c23
// MODE: compile
// CFLAGS: -std=c17 -pedantic
// DIAG: warning: .* \[-Wpedantic\]
// A binary constant is a GNU extension in C17 mode too.
int main(void) { return 0b101; }
