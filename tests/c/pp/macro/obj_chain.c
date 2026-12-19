// FEATURES: pp.obj-macro pp.rescan
// MODE: pp
// Object-like macro whose replacement contains other object-like macros;
// rescanning expands them all.
#define ONE 1
#define TWO ONE + ONE
#define FOUR TWO + TWO
int x = FOUR;
