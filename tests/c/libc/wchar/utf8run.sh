#!/bin/bash
TC=$HOME/.elan/toolchains/leanprover--lean4---v4.15.0/bin
REPO=$(cd "$(dirname "$0")" && cd ../repo && pwd)
SCR=$(cd "$(dirname "$0")" && pwd)
b=$(basename "$1" .c)
cat > /tmp/uw_$b.c <<'WEOF'
#include <locale.h>
int test_main(void);
int main(void) { if (!setlocale(6, "C.UTF-8")) return 200; return test_main(); }
WEOF
"$TC/clang" -std=c2x -nostdinc -isystem "$REPO/include" -isystem "$SCR/include" -c "$1" -Dmain=test_main -o /tmp/ub_$b.o || exit 2
"$TC/clang" -c /tmp/uw_$b.c -o /tmp/uw_$b.o || exit 2
"$TC/clang" -nostdlib -fuse-ld=lld --ld-path="$TC/ld.lld" -dynamic-linker /lib64/ld-linux-x86-64.so.2 "$SCR/start.o" /tmp/ub_$b.o /tmp/uw_$b.o /usr/lib64/libc.so.6 -o /tmp/ub_$b || exit 2
/tmp/ub_$b
echo "exit=$?"
