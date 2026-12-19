// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// 6.9.2p2 - a file-scope object shall not have an incomplete type
struct S;
struct S s;
