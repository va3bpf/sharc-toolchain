# SHARC runtime for g21k

Start-up code, a minimal C library, compiler helpers and the EDG C++ runtime,
for programs built with `sharc-cc` / `sharc-c++` (in the directory above).

Build it once, after g21k and the SHARC build of the EDG front end:

    runtime/build.sh            # EDG checkout in $EDG, default ../edgcpp

This produces `lib/crt0.o`, `lib/libc.a` and `lib/libcxx.a`, and the same
for the ADSP-21478 in `lib/21478/` (`sharc-cc -mADSP21478`). Linking without
`-c`/`-S` then just works:

    sharc-cc -O2 prog.c -o prog.exe
    sharc-c++ -O2 prog.cpp -o prog.exe

## ABI

- `char`, `short`, `int`, `long`, pointers, `float`, `double` and
  `long double` are all one 32-bit word (`CHAR_BIT` is 32). `long long` is
  two words, most significant first.
- `double` is IEEE single precision, matching g21k's default
  (`__DOUBLES_ARE_FLOATS__`).
- There are no 8- or 16-bit types; `<stdint.h>` has only the `least`/`fast`
  forms below 32 bits.

## What is here

| Piece | Source | Notes |
|---|---|---|
| Reset vector, register set-up | `src/crt0.s` (`src/crt0_21478.s`: no vectors, entered at `___sharc_entry`) | Sets the fixed modify registers g21k assumes (m5/m13 = 0, m6/m14 = 1, m7/m15 = -1), clears all L registers, sets MODE1.RND32, points i7/i6 at the top of `seg_stak`. Other interrupt vectors just return. |
| C entry | `src/start.c` | Runs static initialisers, then `exit(main(0, 0))`. |
| Static initialisers | `tools/coff21k.py ctors` | The link driver collects the `__sti__*` functions EDG emits into `__sharc_ctors`. |
| C library | `src/libc/` | `malloc`/`free`/`calloc`/`realloc` (first-fit over `seg_heap`), string functions, `exit`/`abort`/`atexit`/`__cxa_atexit`, unformatted stdio. |
| Compiler helpers | `src/libgcc/` | 32-bit division: a float estimate made exact with the remainder (`divsi3.c`; a bit-by-bit loop took about 415 instructions), and `long long` helpers from g21k's `libgcc2.c`. |
| C++ runtime | EDG `lib_src/` | `operator new`/`delete`, `dynamic_cast`, `typeid`, type-info vtables, guard variables, pure-virtual handler. Built without exceptions. |
| Memory map | `sharc21060.ach`, `sharc21478.ach` | ADSP-21060 internal memory; ADSP-21478 memory after a boot kernel's vector table. `seg_stak`/`seg_heap` sizes must match the crt0. |
| Memory image | `tools/coff21k.py dump` | A linked program's words and symbols, one a line, for a boot loader to pack. |
| Archives | `tools/coff21k.py ar` | ld21k reads a System V archive with a host-endian symbol directory, which GNU ar does not write. |

## Licence

The files that a C program for the ADSP-21478 links by default are under
the MIT licence (SPDX `MIT`, copyright The Open705 authors), so that a
program built with this runtime can carry it under MIT:

| File | Linked as |
|---|---|
| `src/crt0_21478.s` | `lib/21478/crt0.o`, or built again by `sharc-cc -mstack-size=`/`-mheap-size=` |
| `src/start.c` | `__sharc_start` |
| `src/libc/exit.c` | `exit`, `abort`, `atexit`, `__cxa_atexit`, `__dso_handle`, `__sharc_exit_status` |
| `src/libgcc/divsi3.c` | `__divsi3`, `__modsi3`, `__udivsi3`, `__umodsi3` |
| `src/noctors.c` | `__sharc_ctors` when a link brings no table (`sharc-cc` always does) |

`sharc-cc` also links `ctors.o`, which `tools/coff21k.py ctors` writes for
each program: a typedef and a table of the program's own static
initialisers, a null word for a C program.

The rest of the runtime has no licence statement yet: the ADSP-21060
start-up (`src/crt0.s`), the other C library and libgcc files, the headers
in `include/` and `tools/coff21k.py`. A program that calls `malloc`,
`memcpy`, `strlen`, `putchar`, a `long long` helper or the C++ runtime
links some of those too. Check with `coff21k.py syms` which archive members
your program uses.

## g21k naming conventions to know

g21k renames calls to C library functions after the memory space of their
pointer arguments, so `memset(p, ...)` on an ordinary pointer calls
`__memsetD`, and `memcpy` calls `__memcpyDD` (the list is
`gcc/g21k/config/21k/21klibs.gperf`). The library defines those names, plus
the plain names for taking a function's address. Program-memory (`P`)
variants do not exist yet.

## Limits

- No exceptions: failures in the C++ runtime (bad `dynamic_cast` of a
  reference, pure virtual call, failed `new`) call `abort()`.
- `exit` and `abort` store the status in `__sharc_exit_status` (-1 for
  abort) and idle forever.
- No console: `putchar`/`puts`/`fputs` write to `__sharc_log` (1024 words,
  wrapping; `__sharc_log_pos` counts characters). `printf`/`fprintf` are
  declared but not implemented, pending a check of g21k's varargs on
  hardware or a simulator.
- No maths library yet.
- The zero-filled stack and heap arrays are stored in the executable,
  adding about 160 KB to the file.
- Nothing here has been executed yet: it links, but has not been run on a
  simulator or hardware.
