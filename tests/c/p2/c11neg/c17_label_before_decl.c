// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.stmt.labels-c23
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
int main(void){ int i = 1; if (i) goto l; return 2; l: int x = 1; return x-1; }
