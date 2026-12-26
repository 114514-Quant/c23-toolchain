// FEATURES: pp.stringize
// MODE: pp
// ORACLE: any
#define S(x) #x
const char *a = S(  spaced   out  );
const char *b = S(tab	separated);
const char *c = S(x"y");
