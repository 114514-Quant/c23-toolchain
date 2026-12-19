// FEATURES: lang.std.gnu-ext-pre23 lang.std.c17-mode lang.init.empty-braces lang.init.zero-fill
// MODE: compile
// CFLAGS: -std=gnu17
int a[3] = {};
int main(void){ return a[0]+a[1]+a[2]; }
