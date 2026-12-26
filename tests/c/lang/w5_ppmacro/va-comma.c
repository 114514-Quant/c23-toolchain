// FEATURES: pp.va-opt
// MODE: pp
// The comma-elision idiom: the comma appears only when there are variable
// arguments.
#define LOG(fmt, ...) log(fmt __VA_OPT__(,) __VA_ARGS__)
LOG("x")
LOG("x", 1)
