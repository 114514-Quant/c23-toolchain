// FEATURES: pp.va-opt pp.va-args
// MODE: pp
// ORACLE: none
#define LOG(fmt, ...) printf(fmt __VA_OPT__(, __VA_ARGS__))
#define COUNT(...) N(__VA_ARGS__ __VA_OPT__(,) __VA_ARGS__)
int a = COUNT(1, 2, 3);
int b = COUNT();
