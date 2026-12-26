// FEATURES: pp.func-macro
// MODE: compile-fail
// C23 6.10.5p4: the number of arguments shall equal the number of parameters
// when the identifier-list does not end in an ellipsis. ADD is invoked with
// only one argument for two parameters.
#define ADD(a, b) ((a) + (b))
int v = ADD(1);
int n;
