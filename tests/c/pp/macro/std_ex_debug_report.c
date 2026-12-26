// FEATURES: pp.std-examples pp.va-args pp.stringize
// MODE: pp
// C23 6.10.4.5 EXAMPLE 7: variable argument list macro facilities.
#define debug(...) fprintf(stderr, __VA_ARGS__)
#define showlist(...) puts(#__VA_ARGS__)
#define report(test, ...) ((test)? puts(#test): printf(__VA_ARGS__))
debug("Flag");
debug("X = %d\n", x);
showlist(The first, second, and third items.);
report(x>y, "x is %d but y is %d", x, y);
