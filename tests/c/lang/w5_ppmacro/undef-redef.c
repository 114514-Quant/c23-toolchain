// FEATURES: pp.undef pp.redefine
// MODE: pp
// After #undef the name may be defined again with a different replacement.
#define V 1
#undef V
#define V 2
int a = V;
