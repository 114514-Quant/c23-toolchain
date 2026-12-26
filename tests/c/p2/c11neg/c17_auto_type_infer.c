// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.decl.auto
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
struct s { int m; };
int main(void){ auto x = (struct s){1}; return x.m-1; }
