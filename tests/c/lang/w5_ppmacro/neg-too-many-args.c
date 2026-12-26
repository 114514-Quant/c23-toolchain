// FEATURES: pp.func-macro
// C23 6.10.5p4: when the identifier-list does not end in an ellipsis, the
// number of arguments shall equal the number of parameters. ADD takes two
// parameters but is invoked with three arguments.
// MODE: compile-fail
#define ADD(a, b) ((a) + (b))
int v = ADD(1, 2, 3);
int n;
