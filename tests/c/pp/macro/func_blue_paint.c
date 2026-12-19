// FEATURES: pp.rescan
// MODE: pp
// A nonreplaced macro name is no longer available for further replacement,
// even when it is later re-examined followed by '(' — f(2) is not formed.
#define f(x) x f
#define g f
int a = g(1)(2);
