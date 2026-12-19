// FEATURES: pp.stringize
// MODE: compile-fail
// C23 6.10.5.2p1: in the replacement list of a function-like macro, each #
// shall be followed by a parameter as the next pp-token. 'y' is not a
// parameter of F, so the definition violates the constraint.
#define F(x) # y
int n;
