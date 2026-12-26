// FEATURES: pp.paste
// MODE: compile-fail
// C23 6.10.5.3p1: a ## shall not occur at the end of a macro definition's
// replacement list; here ## is the last pp-token of F's replacement list.
#define F(x) x ##
int n;
