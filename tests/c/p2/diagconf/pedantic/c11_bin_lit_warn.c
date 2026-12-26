// FEATURES: lang.diag.pedantic lang.std.pedantic-c23
// MODE: compile
// CFLAGS: -std=c11 -pedantic
// DIAG: warning: .* \[-Wpedantic\]
// A binary constant is a GNU extension before C23: -pedantic warns but
// the compile succeeds.
int main(void) { return 0b101; }
