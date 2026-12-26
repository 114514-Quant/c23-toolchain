// FEATURES: pp.undef
// MODE: pp
// #undef of an identifier that is not currently defined is ignored.
#undef NOT_DEFINED
#define NOT_DEFINED 7
#undef NOT_DEFINED
#undef NOT_DEFINED
int a = NOT_DEFINED;
