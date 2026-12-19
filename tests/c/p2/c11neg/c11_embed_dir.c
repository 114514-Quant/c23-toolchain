// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode pp.embed
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
#embed "data.txt"
int main(void){ return 0; }
