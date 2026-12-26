// FEATURES: lang.lex.float-dec
// MODE: compile-fail
// ORACLE: gcc
// A pure integer constant cannot take a decimal floating suffix: without
// a period or an exponent part it is an integer constant (C23 6.4.4.2).
int bad = 42df;
