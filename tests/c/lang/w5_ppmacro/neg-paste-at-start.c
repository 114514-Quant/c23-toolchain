// FEATURES: pp.paste
// MODE: compile-fail
// C23 6.10.5.3p1: a ## shall not occur at the beginning of a macro
// definition's replacement list; here ## is the first pp-token.
#define F(x) ## x
int n;
