// FEATURES: pp.redefine
// MODE: pp
// A macro may be redefined with an identical token sequence; differing
// whitespace around the tokens is allowed.
#define V 1
#define V 1
#define W  2
#define W 2
int a = V;
int b = W;
