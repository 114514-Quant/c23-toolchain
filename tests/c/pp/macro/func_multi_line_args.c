// FEATURES: pp.func-macro pp.nested-calls
// MODE: pp
// Within a macro invocation new-line is ordinary white space: arguments
// may span several lines.
#define LIST(a, b, c) a; b; c
int i[] = {
  LIST(1,
       2,
       3)
};
