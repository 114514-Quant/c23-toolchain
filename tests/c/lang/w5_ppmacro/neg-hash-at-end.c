// FEATURES: pp.stringize
// MODE: compile-fail
// C23 6.10.5.2p1: each # in the replacement list of a function-like macro
// shall be followed by a parameter. Here # is the last pp-token, so nothing
// follows it and the constraint is violated.
#define F(x) x #
int n;
