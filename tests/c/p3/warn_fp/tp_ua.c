// FEATURES: lang.diag.uninitialized
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: 'c' may be used uninitialized \[-Wmaybe-uninitialized\]
// A use that some path reaches without an assignment must still be reported.
int get(void);
int f(int x) { int c; if (x) c = get(); return c; }
int main(void) { return f(0); }
