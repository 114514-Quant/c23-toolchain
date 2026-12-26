// FEATURES: pp.has-include lang.std.c23-mode
// MODE: compile
// __has_include is usable in #if and defined(__has_include) is true.
#if !defined(__has_include)
#error "__has_include not defined"
#endif
#if __has_include(<stddef.h>)
int ok = 1;
#else
#error "__has_include(<stddef.h>) failed"
#endif
int main(void) { return ok - 1; }
