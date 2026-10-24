#!/bin/sh
# Build the whole SHARC toolchain on a modern 64-bit Linux host: g21k (the
# compiler), the 21k binutils, the EDG C++ front end (edgcpp submodule) and
# the runtime, plus sharcsim for running programs.
# The g21k and binutils sources assume 32-bit pointers and pre-C99 C, so build
# them with -m32 -std=gnu89.
set -e
cd "$(dirname "$0")"
CC="gcc -m32 -std=gnu89 -fpermissive -fcommon -w"

(cd gcc/g21k
 [ -f Makefile ] || ./configure --target=21k --host=i686-unknown-linux
 make CC="gcc -m32" CFLAGS="-g -O1 -std=gnu89 -fpermissive -fcommon -w")

(cd binutils
 touch configure config.h.in
 [ -f config.def ] || CC="$CC" ./configure
 touch config.h config.def
 make CC="$CC")

[ -f edgcpp/CMakeLists.txt ] || git submodule update --init edgcpp
[ -f edgcpp/build/sharc/build.ninja ] ||
  cmake -S edgcpp -B edgcpp/build/sharc -G Ninja \
    -DEDG_MACRO_CONF=linux-gcc-sharc -DCMAKE_BUILD_TYPE=Release
# Only the front end: the EDG runtime is built by runtime/build.sh, through
# g21k, not for the host.
cmake --build edgcpp/build/sharc --target cpfe

runtime/build.sh
make -C sim
