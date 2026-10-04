#!/bin/sh
# Run GCC's c-torture/execute tests through sharc-cc and sharcsim.
#
#   tests/torture.sh TORTURE_DIR [-O..]
#
# TORTURE_DIR is gcc/testsuite/gcc.c-torture/execute from a GCC checkout.
# Writes tests/torture/results.tsv (test, result, detail) and prints a
# summary.  Results: pass; build (did not compile or link); abort (the test
# reported a failure, or exited non-zero); crash (the simulator stopped on an
# unimplemented instruction, bad address, ...); timeout.
T=$(cd "$(dirname "$0")" && pwd)
src=$1
opt=${2:--O2}
out=$T/torture
rm -rf "$out"
mkdir -p "$out"
"$T/../sharc-cc" $opt -c "$T/torture-support.c" -o "$out/support.o" || exit 1
ls "$src"/*.c | xargs -P 16 -n 1 -I{} "$T/torture-one.sh" {} "$out" "$opt" | sort > "$out/results.tsv"
cut -f2 "$out/results.tsv" | sort | uniq -c | sort -rn
