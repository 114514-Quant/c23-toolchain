// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.init.empty-braces
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
int x = {};
int main(void){ return x; }
