// FEATURES: pp.embed lang.std.pedantic-c23
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// DIAG: before C23
static const unsigned char b[] = {
#embed "aux/emb_abc.bin"
};
