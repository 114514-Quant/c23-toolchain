// FEATURES: pp.paste pp.rescan
// MODE: pp
// GLUE pastes the unexpanded arguments (NAME_x); XGLUE expands them first
// (thing_x).
#define GLUE(a, b) a ## b
#define XGLUE(a, b) GLUE(a, b)
#define NAME thing
int GLUE(NAME, _x);
int XGLUE(NAME, _x);
