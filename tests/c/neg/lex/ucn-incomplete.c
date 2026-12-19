// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.4.3 - \u shall be followed by exactly four hexadecimal digits
const char *s = "\u12";
