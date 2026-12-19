// FEATURES: pp.func-macro pp.predef-file-line pp.predef-date-time
// MODE: pp
// ORACLE: gcc
// -E: # stringizes the UNEXPANDED argument, so a dynamic builtin keeps its
// spelling; through the indirection XSTR the argument IS pre-expanded, so
// XSTR(__LINE__) gives the line number as a string (gcc 13).
#define S(x) #x
#define XSTR(x) S(x)
const char *a = S(__LINE__);
const char *b = S(__FILE__);
const char *c = S(__DATE__);
const char *d = S(__TIME__);
const char *e = S(__DATE__ x);
const char *f = S(__FILE__ "lit");
const char *g = XSTR(__LINE__);
