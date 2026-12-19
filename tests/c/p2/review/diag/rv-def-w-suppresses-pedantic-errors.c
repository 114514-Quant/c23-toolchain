// FEATURES: lang.diag.wno lang.diag.pedantic
// MODE: compile
// CFLAGS: -std=c11 -pedantic-errors -w
// ORACLE: none
// Pin: -w suppresses even -pedantic-errors promoted errors. Measured on gcc 13
// (`gcc -std=c11 -pedantic-errors -w` on `0b101` exits 0 with no diagnostics),
// so c23cc's behavior matches gcc here; the "errors are unaffected" comment in
// LangOpts.lean is what diverges from gcc (see report finding F5).
int main(void) { return 0b101; }
