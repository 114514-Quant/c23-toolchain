// FEATURES: pp.std-examples pp.include-macro pp.stringize
// MODE: pp
// C23 6.10.4.5 EXAMPLE 4 (computed include). INCFILE is adapted to
// 'aux/vers ## n' so the header lives in the aux/ subdirectory; the
// token-building semantics are unchanged.
#define str(s) # s
#define xstr(s) str(s)
#define INCFILE(n) aux/vers ## n
#include xstr(INCFILE(2).h)
