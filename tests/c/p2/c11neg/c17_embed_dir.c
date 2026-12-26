// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode pp.embed
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
#embed "data.txt"
int main(void){ return 0; }
