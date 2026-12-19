// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.4.3 - a UCN shall not designate a character below 00A0 other than 0024 0060 0065
const char *s = "\u0041";
