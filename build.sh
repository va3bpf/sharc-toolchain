#!/bin/sh
# Build g21k (compiler) and the 21k binutils on a modern 64-bit Linux host.
# The sources assume 32-bit pointers and pre-C99 C, so build with -m32 -std=gnu89.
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
