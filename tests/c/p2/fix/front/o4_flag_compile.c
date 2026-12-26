// FEATURES: lang.diag.options lang.std.c23-mode
// Numeric optimization levels above 3 are accepted like GCC 13 and map to
// the highest implemented level (-O4 behaves as -O3).
// MODE: compile
// CFLAGS: -O4
int square(int x) { return x * x; }
int main(void) { return square(3) - 9; }
