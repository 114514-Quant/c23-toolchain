// FEATURES: pp.paste pp.obj-macro
// MODE: pp
// ## also works in the replacement list of an object-like macro.
#define GLUED ab ## cd
int x = GLUED;
