// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.decl.attr-std
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
int f(int x){ switch(x){ case 1: x++; [[fallthrough]]; case 2: break; } return x; }
int main(void){ return f(1)-2; }
