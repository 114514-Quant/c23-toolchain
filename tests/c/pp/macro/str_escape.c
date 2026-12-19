// FEATURES: pp.stringize
// MODE: pp
// A \ is inserted before each " and \ of a character constant or string
// literal in the stringizing argument.
#define S(x) # x
const char *a = S("a\b");
const char *b = S('x');
const char *c = S("q");
