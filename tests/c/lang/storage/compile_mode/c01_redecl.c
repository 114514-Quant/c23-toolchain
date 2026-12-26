// FEATURES: lang.decl.storage-extern lang.decl.tentative
// MODE: compile
// Redeclarations: extern + tentative, incomplete then complete array, static function.
extern int obj;
int obj;
extern char buf[];
char buf[8];
static int sf(int);
static int sf(int x) { return x; }
int main(void) { return sf(obj) + buf[0]; }
