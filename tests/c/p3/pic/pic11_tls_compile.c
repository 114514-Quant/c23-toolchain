// FEATURES: lang.thread.tls
// MODE: compile
// CFLAGS: -fPIC
thread_local int tv = 3;
static thread_local int sv;
int touch(int v) { tv += v; sv++; return tv + sv; }
