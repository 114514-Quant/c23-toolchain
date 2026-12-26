// FEATURES: pp.stringize
// MODE: pp
// A \ is inserted before each " and \ of a character-constant or string
// literal token when stringizing.
#define S(x) # x
const char *a = S("hi");
const char *b = S('\\');
const char *c = S('\n');
const char *d = S("a\"b");
