#!/bin/sh
# Build the whole SHARC toolchain on a modern 64-bit Linux host: g21k (the
# compiler), the 21k binutils, the EDG C++ front end (edgcpp submodule) and
# the runtime, plus sharcsim for running programs.
#
#   ./build.sh            C and C++
#   ./build.sh --c-only   C only: no edgcpp (neither fetched nor built), no
#                         libcxx.a; sharc-cc then compiles C and assembly
#
# The g21k and binutils sources assume 32-bit pointers and pre-C99 C, so build
# them with -m32 -std=gnu89.
set -e
cd "$(dirname "$0")"
cxx=1
case $1 in
  --c-only) cxx=0 ;;
  "") ;;
  *) echo "usage: $0 [--c-only]" >&2; exit 1 ;;
esac

# -m32 needs the kernel's asm/ headers for i386, which come with gcc-multilib.
# Without it, the x86_64 ones serve: they cover both.
M32=-m32
if ! echo '#include <errno.h>' | gcc -m32 -E -x c - >/dev/null 2>&1; then
  mkdir -p build-host/include
  [ -e build-host/include/asm ] || ln -s /usr/include/x86_64-linux-gnu/asm build-host/include/asm
  M32="-m32 -I$PWD/build-host/include"
fi
CC="gcc $M32 -std=gnu89 -fpermissive -fcommon -w"

(cd gcc/g21k
 [ -f Makefile ] || ./configure --target=21k --host=i686-unknown-linux
 make CC="gcc $M32" CFLAGS="-g -O1 -std=gnu89 -fpermissive -fcommon -w")

(cd binutils
 touch configure config.h.in
 [ -f config.def ] || CC="$CC" ./configure
 touch config.h config.def
 make CC="$CC")

if [ $cxx = 1 ]; then
  [ -f edgcpp/CMakeLists.txt ] || git submodule update --init edgcpp
  [ -f edgcpp/build/sharc/build.ninja ] ||
    cmake -S edgcpp -B edgcpp/build/sharc -G Ninja \
      -DEDG_MACRO_CONF=linux-gcc-sharc -DCMAKE_BUILD_TYPE=Release
  # Only the front end: the EDG runtime is built by runtime/build.sh, through
  # g21k, not for the host.
  cmake --build edgcpp/build/sharc --target cpfe
  runtime/build.sh
else
  runtime/build.sh --c-only
fi
make -C sim
