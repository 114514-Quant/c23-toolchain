// FEATURES: pp.func-macro
// MODE: pp
// White space between the macro name and the ( is allowed in an invocation
// (but not in the definition).
#define F(x) x
int a = F (1);
int b = F
(2);
