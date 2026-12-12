# Tests

Everything here runs SHARC programs under `sim/sharcsim`, a standalone
ADSP-21060 simulator built on MAME's SHARC interpreter. Build everything
first with `./build.sh`.

## Differential tests

    tests/run.sh [-O0|-O2 ...] [test.c ...]

Each test (`*.c`, `*.cpp`) prints `name=value` lines through `out.h`. The
same source is built for the host with GCC and for the SHARC with
`sharc-cc`; the outputs must match. A test whose first line is
`/* sharc-cc: FLAGS */` is built for the SHARC with those flags. By default every test runs at `-O0` and
`-O2`. Outputs are kept in `tests/out/`.

Tests avoid what legitimately differs between the two: `char`, `short`,
`long` and `double` widths, `sizeof`, and exact float division (the SHARC
divides by a reciprocal approximation, so quotients are checked to ~2^-21).

| Test | Covers |
|---|---|
| `int.c` | 32-bit arithmetic, division, shifts, comparisons |
| `longlong.c` | 64-bit arithmetic, shifts, conversions to and from float |
| `float.c` | float arithmetic (bit-exact where IEEE requires it), conversions |
| `control.c` | calls, recursion, function pointers, varargs, switch tables, bitfields, structs by value, goto |
| `memory.c` | malloc/free/realloc/calloc (including coalescing), string functions |
| `c11.c` | C99/C11 through EDG (`-std=c11`): declarations anywhere, designated initialisers, compound literals, `_Bool`, inline, 64-bit shift registers |
| `msub.c` | a multiply-subtract whose minuend reaches MRF through two registers (reload1.c's tertiary input reload) |
| `sfconst.c` | a register holding a float constant is not taken for an int constant (reload's `find_equiv_reg`) |
| `cxx.cpp` | virtual and multiple inheritance, dynamic_cast, typeid, templates, lambdas, move, guarded statics, new[]/delete[], placement new |

## GCC torture tests

    tests/torture.sh GCC/gcc/testsuite/gcc.c-torture/execute [-O..]

Runs GCC's `c-torture/execute` suite (a sparse checkout of GCC is enough).
Each test is wrapped with `torture-compat.h` and linked with
`torture-support.c`, and built with `-DSTACK_SIZE=16384` as for a small
target. Results go to `tests/torture/results.tsv`: pass, build (does not
compile or link), abort (the test detected a failure), crash (the simulator
stopped), or timeout.

Many failures are expected rather than bugs:

- the test assumes 8-bit `char`, 16-bit `short` or 64-bit `long`;
- it needs C99 or later GCC features (GCC 2.3.3 is C89 with GNU
  extensions; `__attribute__` is removed by `torture-compat.h`);
- it uses nested functions, whose trampolines run code on the stack, which
  the SHARC cannot do (the stack is in data memory);
- it hits a known bug of GCC 2.3.3's optimiser that later GCCs fixed (for
  example 20001027-1, alias analysis; 991202-3, folding of `(a*65536)/8`;
  930408-1 and 20030903-1, switch on an enum).

sharcsim prints a backtrace when a program calls `abort()`, which locates
the failing check.
