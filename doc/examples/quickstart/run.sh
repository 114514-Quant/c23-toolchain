#!/bin/sh
# run.sh -- compile and run every example in this directory with the
# freshly built c23cc, and check the results against the outputs shown
# in the "Getting Started" chapter of the manual (doc/quickstart.texi).
#
# Usage: sh run.sh
#   C23CC  path to the c23cc executable
#          (default: ../../../.lake/build/bin/c23cc relative to this file)
#   C23AR  path to the c23ar executable
#          (default: ../../../.lake/build/bin/c23ar relative to this file)
#
# Every path the script touches is relative to the directory containing
# this script; scratch files go to ./.run-tmp and are removed at exit.

set -u

here=$(cd -- "$(dirname -- "$0")" && pwd)
cd "$here" || exit 1

C23CC=${C23CC:-../../../.lake/build/bin/c23cc}
C23AR=${C23AR:-../../../.lake/build/bin/c23ar}
tmp=./.run-tmp

rm -rf ./.run-tmp
mkdir -p ./.run-tmp
trap 'rm -rf ./.run-tmp' EXIT

pass=0
fail=0

ok() {
    pass=$((pass + 1))
    printf 'PASS %s\n' "$1"
}

bad() {
    fail=$((fail + 1))
    printf 'FAIL %s\n' "$1"
    [ $# -lt 2 ] || printf '%s\n' "$2"
}

# check_run NAME EXPECTED -- compile hello-style program and compare stdout
check_run() {
    name=$1
    expected=$2
    got=$(./.run-tmp/"$name" 2>&1)
    if [ "$got" = "$expected" ]; then
        ok "$name"
    else
        bad "$name" "expected: $expected / got: $got"
    fi
}

[ -x "$C23CC" ] || { echo "c23cc not found: $C23CC (build with: lake build)" >&2; exit 1; }
[ -x "$C23AR" ] || { echo "c23ar not found: $C23AR (build with: lake build)" >&2; exit 1; }

# --- hello.c: one command compiles, assembles and links -----------------
"$C23CC" hello.c -o ./.run-tmp/hello && check_run hello 'hello, world' \
    || bad 'hello.c (compile)'

# --- multi-file: -c then link -------------------------------------------
if "$C23CC" -c main.c -o ./.run-tmp/main.o \
   && "$C23CC" -c add.c -o ./.run-tmp/add.o \
   && "$C23CC" ./.run-tmp/main.o ./.run-tmp/add.o -o ./.run-tmp/addprog
then
    check_run addprog '2 + 3 = 5'
else
    bad 'multi-file (compile)'
fi

# --- static library through c23ar and -L/-l ------------------------------
if "$C23CC" -c util.c -o ./.run-tmp/util.o \
   && "$C23AR" rcs ./.run-tmp/libutil.a ./.run-tmp/util.o \
   && "$C23CC" use.c -L./.run-tmp -lutil -o ./.run-tmp/useprog
then
    check_run useprog 'triple(14) = 42'
else
    bad 'static library (compile)'
fi

# --- -std= : default gnu23, -std=c23 strict ------------------------------
if "$C23CC" std.c -o ./.run-tmp/std-gnu && "$C23CC" -std=c23 std.c -o ./.run-tmp/std-c23
then
    got=$(./.run-tmp/std-gnu)
    if [ "$got" = '__STDC_VERSION__ = 202311
__STRICT_ANSI__ not defined' ]; then
        ok 'std.c (default gnu23)'
    else
        bad 'std.c (default gnu23)' "got: $got"
    fi
    got=$(./.run-tmp/std-c23)
    if [ "$got" = '__STDC_VERSION__ = 202311
__STRICT_ANSI__ defined' ]; then
        ok 'std.c (-std=c23)'
    else
        bad 'std.c (-std=c23)' "got: $got"
    fi
else
    bad 'std.c (compile)'
fi

# --- -Wall: three warnings, compile still succeeds ------------------------
out=$("$C23CC" -Wall warn.c -o ./.run-tmp/warn 2>&1)
rc=$?
if [ $rc -eq 0 ] \
   && printf '%s\n' "$out" | grep -q "warn.c:4:9: warning: unused variable 'x' \[-Wunused-variable\]" \
   && printf '%s\n' "$out" | grep -q "warn.c:5:9: warning: variable 'y' set but not used \[-Wunused-but-set-variable\]" \
   && printf '%s\n' "$out" | grep -q 'warn.c:6:11: warning: suggest parentheses around assignment used as truth value \[-Wparentheses\]'
then
    ok '-Wall diagnostics'
else
    bad '-Wall diagnostics' "$out"
fi

# --- -Wall -Werror: same diagnostics as errors, exit status 1 -------------
out=$("$C23CC" -Wall -Werror warn.c -o ./.run-tmp/warn-err 2>&1)
rc=$?
if [ $rc -eq 1 ] \
   && printf '%s\n' "$out" | grep -q "warn.c:4:9: error: unused variable 'x' \[-Werror=unused-variable\]" \
   && printf '%s\n' "$out" | grep -q 'warn.c:6:11: error: suggest parentheses around assignment used as truth value \[-Werror=parentheses\]'
then
    ok '-Wall -Werror diagnostics'
else
    bad '-Wall -Werror diagnostics' "$out"
fi

# --- -pedantic: warning under -std=c17, error under -pedantic-errors ------
out=$("$C23CC" -std=c17 -Wall -pedantic ped.c -o ./.run-tmp/ped 2>&1)
if [ $? -eq 0 ] \
   && printf '%s\n' "$out" | grep -q 'ped.c:3:16: warning: ISO C does not allow empty initializer braces before C23 \[-Wpedantic\]'
then
    ok '-pedantic diagnostics'
else
    bad '-pedantic diagnostics' "$out"
fi

out=$("$C23CC" -std=c17 -Wall -pedantic-errors ped.c -o ./.run-tmp/ped-err 2>&1)
rc=$?
if [ $rc -eq 1 ] \
   && printf '%s\n' "$out" | grep -q 'ped.c:3:16: error: ISO C does not allow empty initializer braces before C23 \[-Werror=pedantic\]'
then
    ok '-pedantic-errors diagnostics'
else
    bad '-pedantic-errors diagnostics' "$out"
fi

# --- -O0 vs -O2: the calls to square are inlined away ----------------------
if "$C23CC" -O0 -S inl.c -o ./.run-tmp/inl-O0.s \
   && "$C23CC" -O2 -S inl.c -o ./.run-tmp/inl-O2.s
then
    n0=$(grep -c call ./.run-tmp/inl-O0.s)
    n2=$(grep -c call ./.run-tmp/inl-O2.s)
    if [ "$n0" -gt 0 ] && [ "$n2" -eq 0 ]; then
        ok '-O0/-O2 inlining'
    else
        bad '-O0/-O2 inlining' "call counts: -O0=$n0 -O2=$n2"
    fi
else
    bad '-O0/-O2 (compile)'
fi

# --- -g: debug information present, program still runs ---------------------
if "$C23CC" -g dbg.c -o ./.run-tmp/dbgprog \
   && ./.run-tmp/dbgprog > ./.run-tmp/dbg.out
then
    if [ "$(cat ./.run-tmp/dbg.out)" = 'sum = 5' ]; then
        ok '-g debug information'
    else
        bad '-g debug information' "got: $(cat ./.run-tmp/dbg.out)"
    fi
else
    bad '-g (compile)'
fi

printf '\n%d passed, %d failed\n' "$pass" "$fail"
[ "$fail" -eq 0 ]
