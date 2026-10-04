#!/bin/sh
# One c-torture test for torture.sh: build, run, print "name<TAB>result<TAB>detail".
f=$1 out=$2 opt=$3
G=$(cd "$(dirname "$0")/.." && pwd)
name=$(basename "$f" .c)
# As a small-memory target would: STACK_SIZE (the stack is 0x4000 words),
# torture-compat.h first (GCC 2.3.3's cpp takes no function-like -D macros),
# and the modern built-ins supplied by torture-support.c.
printf '#include "%s"\n#include "%s"\n' "$G/tests/torture-compat.h" "$f" > "$out/$name.c"
if ! timeout 60 "$G/sharc-cc" $opt -w -DSTACK_SIZE=16384 -I"$(dirname "$f")" "$out/$name.c" "$out/support.o" -o "$out/$name.exe" > "$out/$name.build" 2>&1; then
  detail=$(grep -m1 -E 'error|Error|Undefined|undefined|unsupported' "$out/$name.build" | tr '\t' ' ' | cut -c1-120)
  if grep -q 'Undefined' "$out/$name.build"; then
    detail="undefined: $(awk '/^ Symbol/{f=1;next} f&&NF{print $1}' "$out/$name.build" | head -4 | tr '\n' ' ')"
  fi
  printf '%s\tbuild\t%s\n' "$name" "$detail"
  exit 0
fi
timeout 60 "$G/sim/sharcsim" -c 200000000 "$out/$name.exe" > "$out/$name.out" 2> "$out/$name.sim"
status=$?
detail=$(head -1 "$out/$name.sim" | tr '\t' ' ' | cut -c1-120)
case $status in
  0) printf '%s\tpass\t\n' "$name" ;;
  124) printf '%s\ttimeout\t\n' "$name" ;;
  134)
    case $detail in
      *"abort() called"*) printf '%s\tabort\t\n' "$name" ;;
      *"cycle limit"*) printf '%s\ttimeout\t%s\n' "$name" "$detail" ;;
      *) printf '%s\tcrash\t%s\n' "$name" "$detail" ;;
    esac ;;
  *) printf '%s\tabort\texit status %s\n' "$name" "$status" ;;
esac
