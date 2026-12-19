// FEATURES: pp.va-args
// C23 6.10.5p1: __VA_ARGS__ shall only occur in the replacement list of a
// variadic macro (one whose identifier-list ends in an ellipsis). F is not
// variadic, so using __VA_ARGS__ in its replacement list violates the
// constraint.
// MODE: compile-fail
#define F(x) (__VA_ARGS__)
int v = F(1);
int n;
