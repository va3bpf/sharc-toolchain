#!/bin/sh
# Build the g21k runtime: lib/crt0.o, lib/libc.a (C library and compiler
# helpers) and lib/libcxx.a (the EDG C++ runtime, compiled through the
# SHARC build of the EDG front end).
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
mkdir -p "$B/tools" "$B/c" "$B/cxx" "$R/lib"

# The g21k driver looks up its passes with -B.
ln -s "$G/gcc/g21k/cpp" "$G/gcc/g21k/cc1" "$G/binutils/asm/a21000" \
      "$G/binutils/link/ld21k" "$B/tools/"
cc() {
  ADI_DSP=$G/gcc/adi_dsp "$G/gcc/g21k/g21k" -B"$B/tools/" -mADSP21060 -mainrts -O2 \
    -nostdinc -I"$R/include" "$@"
}

cc -c "$R/src/crt0.s" -o "$R/lib/crt0.o"

# One object per function, so the linker pulls in only what is used.
cc -c "$R/src/start.c" -o "$B/c/start.o"
cc -c "$R/src/noctors.c" -o "$B/c/noctors.o"
cc -c "$R/src/libc/malloc.c" -o "$B/c/malloc.o"
cc -c "$R/src/libc/exit.c" -o "$B/c/exit.o"
cc -c "$R/src/libc/stdio.c" -o "$B/c/stdio.o"
for f in memcpy memmove memset memcmp strlen strcmp strcpy; do
  cc -DL_$f -c "$R/src/libc/string.c" -o "$B/c/$f.o"
done
for f in abs labs; do
  cc -DL_$f -c "$R/src/libc/misc.c" -o "$B/c/$f.o"
done
for f in udivsi3 umodsi3 divsi3 modsi3; do
  cc -DL_$f -c "$R/src/libgcc/divsi3.c" -o "$B/c/$f.o"
done
cc -c "$R/src/libgcc/fixunssfdi.c" -o "$B/c/fixunssfdi.o"
for f in muldi3 divdi3 moddi3 udivdi3 umoddi3 negdi2 lshrdi3 lshldi3 ashldi3 ashrdi3 \
         udivmoddi4 fixsfdi floatdisf cmpdi2 ucmpdi2; do
  # libgcc2.c only sees tconfig.h, so pass the tm.h settings it needs.
  cc -DADI -DIN_LIBGCC2 -DBITS_PER_UNIT=32 -DWORDS_BIG_ENDIAN=1 \
     -I"$G/gcc/g21k" -I"$G/gcc/g21k/config" \
     -DL_$f -c "$R/src/libgcc/libgcc2.c" -o "$B/c/$f.o"
done
python3 "$R/tools/coff21k.py" ar "$R/lib/libc.a" "$B"/c/*.o

if [ $cxx = 0 ]; then
  echo "built $R/lib: crt0.o libc.a (C only)"
  exit 0
fi

# The EDG runtime is C++ (in .c files); translate it to C, then compile.
# Left out: c99_complex (needs _Float16) and new_aligned (needs
# posix_memalign).  Exceptions are disabled, so failures abort instead,
# without printing a message (there is no console).
for src in "$EDG"/lib_src/*.c; do
  f=$(basename "$src" .c)
  case $f in c99_complex|new_aligned) continue ;; esac
  EDG_BASE=$EDG/bases/sharc21k "$EDG/build/sharc/bin/cpfe" --building_runtime \
    --c++23 --no_exceptions -DEXCEPTION_HANDLING=0 \
    -DDISPLAY_ABORT_DESCRIPTION=0 -DFLUSH_ON_ABORT=0 -I"$EDG/lib_src" \
    --sys_include="$EDG/include_c++" --sys_include="$R/include" \
    --gen_c_file_name "$B/cxx/$f.c" "$src"
  cc -c "$B/cxx/$f.c" -o "$B/cxx/$f.o"
done
python3 "$R/tools/coff21k.py" ar "$R/lib/libcxx.a" "$B"/cxx/*.o

echo "built $R/lib: crt0.o libc.a libcxx.a"
