// FEATURES: pp.func-macro
// MODE: pp
// A function-like macro name not followed by ( as the next preprocessing
// token is not invoked.
#define F(x) (x)
int F; int (*g)(int) = F;
int a = F(1) + F (2);
