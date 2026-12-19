// FEATURES: pp.obj-macro pp.undef
// MODE: pp
// #undef ends the definition; a different definition may then be installed.
#define V 1
int a = V;
#undef V
#define V 2
int b = V;
#undef V
int c = V;
