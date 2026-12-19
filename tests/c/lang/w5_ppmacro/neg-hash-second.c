// FEATURES: pp.stringize
// MODE: compile-fail
// C23 6.10.5.2p1: every # in the replacement list must be followed by a
// parameter. The first # is fine, but the second one is followed by the
// pp-number 1, which is not a parameter of F.
#define F(x) #x # 1
int n;
