// FEATURES: lang.diag.unused
// MODE: compile
// CFLAGS: -Wall
// DIAG: warning: .* \[-Wunused-value\]
// A statement whose value is computed but never used is diagnosed with
// -Wunused-value (enabled by -Wall).
int f(int x) { x + 1; return x; }
int main(void) { return f(1); }
