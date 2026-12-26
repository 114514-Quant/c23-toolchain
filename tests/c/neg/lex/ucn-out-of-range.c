// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.4.3 - a UCN shall not designate a value beyond 10FFFF
const char *s = "\U00110000";
