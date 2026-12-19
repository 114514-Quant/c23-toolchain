// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.4.3 - a universal character name shall not designate a surrogate
const char *s = "\uD800";
