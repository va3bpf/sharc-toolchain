/* 32-bit division and remainder (runtime/src/libgcc/divsi3.c): edge
   values one by one, then sums over many quotients of every size, from
   1 to near 2^32, where a float estimate is furthest off. */
#include "out.h"

volatile unsigned edges[] = {
  0, 1, 2, 3, 7, 10, 255, 256, 1000, 48000, 65535, 65536, 1048575,
  1048576, 1048577, 16777215, 16777216, 16777217, 1000000007u,
  0x3fffffffu, 0x40000000u, 0x7ffffffeu, 0x7fffffffu, 0x80000000u,
  0x80000001u, 0xc0000000u, 0xfffffffeu, 0xffffffffu
};

#define N(a) (int)(sizeof(a) / sizeof((a)[0]))

static unsigned seed = 12345;

/* xorshift32: the same numbers on the host and the SHARC */
static unsigned next(void)
{
  seed ^= seed << 13;
  seed ^= seed >> 17;
  seed ^= seed << 5;
  return seed;
}

int main(void)
{
  int i, j, k;

  for (i = 0; i < N(edges); i++)
    for (j = 0; j < N(edges); j++) {
      unsigned a = edges[i], b = edges[j];
      int sa = (int)a, sb = (int)b;

      if (b == 0)
        continue;
      out_u("udiv", a / b);
      out_u("umod", a % b);
      if (!(sa == -2147483647 - 1 && sb == -1)) {
        out_i("div", sa / sb);
        out_i("mod", sa % sb);
      }
    }
  /* each shift of the divisor: quotients from about 2^32 down to 1 */
  for (k = 0; k < 32; k++) {
    unsigned qs = 0, rs = 0;
    int sq = 0, sr = 0;

    for (i = 0; i < 400; i++) {
      unsigned a = next(), b = next() >> k;
      int sa = (int)next(), sb = (int)(next() >> k);

      if (b == 0)
        b = 1;
      qs += a / b;
      rs += a % b;
      if (sb == 0)
        sb = 3;
      if (i & 1)
        sb = -sb;
      if (!(sa == -2147483647 - 1 && sb == -1)) {
        sq += sa / sb;
        sr += sa % sb;
      }
    }
    out_u("usum_q", qs);
    out_u("usum_r", rs);
    out_i("ssum_q", sq);
    out_i("ssum_r", sr);
  }
  return 0;
}
