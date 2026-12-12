#!/bin/sh
# Differential tests: build each test for the host and for the SHARC, run
# the SHARC build under sharcsim, and compare the output.
#
#   tests/run.sh [-O0|-O2|...] [test.c|test.cpp ...]
#
# Needs sim/sharcsim (make -C sim) and the runtime (runtime/build.sh).
# Prints PASS/FAIL per test and optimisation level; exits non-zero on any
# failure.  Outputs are kept in tests/out/.  A test whose first line is
# "/* sharc-cc: FLAGS */" is built for the SHARC with those flags.
T=$(cd "$(dirname "$0")" && pwd)
G=$(dirname "$T")
levels= tests=
for a; do
  case $a in
    -O*) levels="$levels $a" ;;
    *) tests="$tests $a" ;;
  esac
done
[ -n "$levels" ] || levels="-O0 -O2"
[ -n "$tests" ] || tests=$(cd "$T" && ls *.c *.cpp | grep -v '^torture-')
mkdir -p "$T/out"

fail=0
for t in $tests; do
  t=$(basename "$t")
  name=${t%.*}
  case $t in
    *.cpp) host="g++ -std=c++20" ;;
    *) host="gcc -std=gnu99" ;;
  esac
  if ! $host -O1 -w -I"$T" -o "$T/out/$name.host" "$T/$t" ||
     ! "$T/out/$name.host" > "$T/out/$name.expected"; then
    echo "ERROR $name: host build or run failed"
    fail=1
    continue
  fi
  # sharc-cc flags of this test: a first line "/* sharc-cc: FLAGS */"
  flags=$(sed -n '1s|^/\* sharc-cc: \(.*\) \*/$|\1|p' "$T/$t")
  for O in $levels; do
    tag=$name$O
    if ! "$G/sharc-cc" $O $flags -I"$T" "$T/$t" -o "$T/out/$tag.exe" > "$T/out/$tag.build" 2>&1; then
      echo "FAIL $tag: SHARC build failed (tests/out/$tag.build)"
      fail=1
      continue
    fi
    "$G/sim/sharcsim" "$T/out/$tag.exe" > "$T/out/$tag.actual" 2> "$T/out/$tag.sim"
    status=$?
    if [ $status -ne 0 ]; then
      echo "FAIL $tag: exit status $status: $(head -1 "$T/out/$tag.sim")"
      fail=1
    elif ! cmp -s "$T/out/$name.expected" "$T/out/$tag.actual"; then
      n=$(diff "$T/out/$name.expected" "$T/out/$tag.actual" | grep -c '^>')
      echo "FAIL $tag: $n differing lines; first:"
      diff "$T/out/$name.expected" "$T/out/$tag.actual" | head -6 | sed 's/^/    /'
      fail=1
    else
      echo "PASS $tag ($(wc -l < "$T/out/$name.expected") results)"
    fi
  done
done
exit $fail
