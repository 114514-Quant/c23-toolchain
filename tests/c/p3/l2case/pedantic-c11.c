// FEATURES: lang.std.pedantic-c23 lang.diag.pedantic
// MODE: compile
// CFLAGS: -std=c11 -pedantic
// DIAG: warning: .*GNU extension.*\[-Wpedantic\]
// Case ranges are a GNU extension: -pedantic warns in strict ISO mode.
int f(int x) { switch (x) { case 1 ... 5: return 1; } return 0; }
int main(void) { return f(0); }
