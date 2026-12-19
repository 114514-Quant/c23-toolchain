// FEATURES: lang.decl.storage-static lang.expr.const-expr
// MODE: compile-fail
// C23 6.6p7: initializer of a static-storage object shall be a constant expression
int v = 1;
int k = v;
