// FEATURES: lang.lex.float-dec
// MODE: compile-fail
// ORACLE: gcc
// A decimal floating suffix must be all-lower or all-upper; a mixed-case
// spelling is not a valid suffix (C23 6.4.4.2).
_Decimal32 bad = 1.0Df;
