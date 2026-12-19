// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -Wno-such-flag-xyz
// NODIAG: error:
// An unknown -Wno-... option is silently accepted (GCC does not warn
// about unknown -Wno- options), the compile succeeds.
int main(void) { return 0; }
