/* A product sum the compiler keeps in the multiplier's MRF, returned by
   a conditional move: g21k once folded that into "if ne r0=mrf;", which
   the assembler rejects (the move is r0=MR0F). From the IC-705's vocoder
   self-test (dv/ambe_play.c dv_selftest). */
#include "out.h"

#define N 40

void fill(int *x, int f)
{
  int i;
  for (i = 0; i < N; i++)
    x[i] = (i * 37 + f * 11) % 101 - 50;
}

int test(int k)
{
  int x[N];
  int f, i, sum = 0, t = 0;

  for (f = 0; f < 3; f++) {
    t = k;
    fill(x, f + k);             /* a call: the sum lives across it */
    t = k - t + f;
    for (i = 0; i < N; i++)
      sum += x[i] * (i + 1);
  }
  return k == 2 || k == 4 ? t : sum;
}

int main(void)
{
  int k;
  for (k = 0; k < 6; k++)
    out_i("mrf", test(k));
  return 0;
}
