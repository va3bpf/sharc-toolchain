#!/bin/sh
# Build the g21k runtime for each target:
#   lib/        ADSP-21060: crt0.o libc.a libcxx.a
#   lib/21478/  ADSP-21478: the same three, for programs a boot kernel loads
# libc.a holds the C library and compiler helpers, libcxx.a the EDG C++
# runtime, compiled through the SHARC build of the EDG front end.
#
#   runtime/build.sh            (EDG checkout: $EDG, default the edgcpp submodule)
#   runtime/build.sh --c-only   crt0.o and libc.a only, no EDG needed
set -e
cxx=1
[ "$1" = --c-only ] && cxx=0
R=$(cd "$(dirname "$0")" && pwd)
G=$(dirname "$R")
EDG=${EDG:-$G/edgcpp}
B=$R/build
rm -rf "$B" "$R/lib"
mkdir -p "$B/tools" "$B/cxx"

# The g21k driver looks up its passes with -B.
ln -s "$G/gcc/g21k/cpp" "$G/gcc/g21k/cc1" "$G/binutils/asm/a21000" \
      "$G/binutils/link/ld21k" "$B/tools/"

# The EDG runtime is C++ (in .c files); translate it to C once, for every
# target.  Left out: c99_complex (needs _Float16) and new_aligned (needs
# posix_memalign).  Exceptions are disabled, so failures abort instead,
# without printing a message (there is no console).
if [ $cxx = 1 ]; then
  for src in "$EDG"/lib_src/*.c; do
    f=$(basename "$src" .c)
    case $f in c99_complex|new_aligned) continue ;; esac
    EDG_BASE=$EDG/bases/sharc21k "$EDG/build/sharc/bin/cpfe" --building_runtime \
      --c++23 --no_exceptions -DEXCEPTION_HANDLING=0 \
      -DDISPLAY_ABORT_DESCRIPTION=0 -DFLUSH_ON_ABORT=0 -I"$EDG/lib_src" \
      --sys_include="$EDG/include_c++" --sys_include="$R/include" \
      --gen_c_file_name "$B/cxx/$f.c" "$src"
  done
fi

# build_target PART LIBDIR CRT0: the runtime for one processor.
build_target() {
  part=$1 lib=$2 crt0=$3
  o=$B/$part
  mkdir -p "$o/c" "$o/cxx" "$lib"
  cc() {
    ADI_DSP=$G/gcc/adi_dsp "$G/gcc/g21k/g21k" -B"$B/tools/" -m$part -mainrts -O2 \
      -nostdinc -I"$R/include" "$@"
  }

  cc -c "$R/src/$crt0" -o "$lib/crt0.o"

  # One object per function, so the linker pulls in only what is used.
  cc -c "$R/src/start.c" -o "$o/c/start.o"
  cc -c "$R/src/noctors.c" -o "$o/c/noctors.o"
  cc -c "$R/src/libc/malloc.c" -o "$o/c/malloc.o"
  cc -c "$R/src/libc/exit.c" -o "$o/c/exit.o"
  cc -c "$R/src/libc/stdio.c" -o "$o/c/stdio.o"
  for f in memcpy memmove memset memcmp strlen strcmp strcpy strchr strncmp; do
    cc -DL_$f -c "$R/src/libc/string.c" -o "$o/c/$f.o"
  done
  for f in abs labs; do
    cc -DL_$f -c "$R/src/libc/misc.c" -o "$o/c/$f.o"
  done
  for f in udivsi3 umodsi3 divsi3 modsi3; do
    cc -DL_$f -c "$R/src/libgcc/divsi3.c" -o "$o/c/$f.o"
  done
  cc -c "$R/src/libgcc/fixunssfdi.c" -o "$o/c/fixunssfdi.o"
  for f in muldi3 divdi3 moddi3 udivdi3 umoddi3 negdi2 lshrdi3 lshldi3 ashldi3 ashrdi3 \
           udivmoddi4 fixsfdi floatdisf cmpdi2 ucmpdi2; do
    # libgcc2.c only sees tconfig.h, so pass the tm.h settings it needs.
    cc -DADI -DIN_LIBGCC2 -DBITS_PER_UNIT=32 -DWORDS_BIG_ENDIAN=1 \
       -I"$G/gcc/g21k" -I"$G/gcc/g21k/config" \
       -DL_$f -c "$R/src/libgcc/libgcc2.c" -o "$o/c/$f.o"
  done
  python3 "$R/tools/coff21k.py" ar "$lib/libc.a" "$o"/c/*.o

  if [ $cxx = 1 ]; then
    for c in "$B"/cxx/*.c; do
      cc -c "$c" -o "$o/cxx/$(basename "$c" .c).o"
    done
    python3 "$R/tools/coff21k.py" ar "$lib/libcxx.a" "$o"/cxx/*.o
  fi
  echo "built $lib: $(cd "$lib" && echo *)"
}

build_target ADSP21060 "$R/lib" crt0.s
build_target ADSP21478 "$R/lib/21478" crt0_21478.s
