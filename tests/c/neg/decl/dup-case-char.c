// FEATURES: lang.diag.case-dup
// MODE: compile-fail
// 6.8.5.3 - no two case labels shall have the same value
int f(char v) { switch (v) { case 'a': case 'a': break; } return 0; }
