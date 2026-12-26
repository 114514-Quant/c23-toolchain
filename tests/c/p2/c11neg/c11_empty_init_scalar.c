// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.init.empty-braces
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
int x = {};
int main(void){ return x; }
