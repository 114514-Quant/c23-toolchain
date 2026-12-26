// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// 6.7.3.2 - a member shall have a complete type
struct A;
struct B { struct A a; };
