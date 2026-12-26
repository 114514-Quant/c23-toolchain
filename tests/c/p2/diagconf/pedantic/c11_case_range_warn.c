// FEATURES: lang.diag.pedantic
// MODE: compile
// CFLAGS: -std=c11 -pedantic
// DIAG: warning: .* \[-Wpedantic\]
// Case ranges are a GNU extension: -pedantic warns.
int f(int x) { switch (x) { case 1 ... 5: return 1; } return 0; }
