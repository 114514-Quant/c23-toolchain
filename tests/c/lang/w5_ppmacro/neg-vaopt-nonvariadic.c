// FEATURES: pp.va-opt
// C23 6.10.5p1: __VA_OPT__ may only occur in the replacement list of a
// variadic macro. F is not variadic, so its replacement list violates the
// constraint.
// MODE: compile-fail
#define F(x) __VA_OPT__(x)
int v = F(1);
int n;
