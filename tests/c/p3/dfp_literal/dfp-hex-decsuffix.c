// FEATURES: lang.lex.float-dec
// MODE: compile-fail
// ORACLE: gcc
// A hexadecimal floating constant cannot take a decimal floating suffix
// (C23 6.4.4.2: the df/dd/dl suffixes follow the decimal exponent part).
double bad = 0x1p3df;
