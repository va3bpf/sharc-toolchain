/* (a + b) / 2: g21k once compiled it to the ALU's "(a+b)/2", which
   rounds the half (to nearest, or down with TRUNC) where C truncates
   toward 0, and stopped with an internal error on long long sums. From
   the IC-705's D-STAR vocoder (Cik[i][1] = (Ri[2i-1] + Ri[2i]) / 2) and
   Codec 2 (the mean of two 64-bit LSPs). */
#include "out.h"

volatile int v[] = { 6959, 6958, -6959, -6958, 1, -1, 3, -3, 0,
                     1073741823, -1073741823 };
volatile unsigned u[] = { 0, 1, 3, 0x7fffffffu, 0x80000000u, 0xfffffffeu };
volatile long long w[] = { 5, -5, 4000000001LL, -4000000001LL, 7 };

#define N(a) (int)(sizeof(a) / sizeof((a)[0]))

int avg_arr(const int *r, int i) { return (r[2 * i - 1] + r[2 * i]) / 2; }
int avg(int a, int b) { return (a + b) / 2; }
unsigned uavg(unsigned a, unsigned b) { return (a + b) / 2; }
long long wavg(long long a, long long b) { return (a + b) / 2; }

int main(void)
{
  int r[3], i, j;
  for (i = 0; i < N(v); i++)
    for (j = 0; j < N(v); j++) {
      r[1] = v[i];
      r[2] = v[j];
      out_i("avg_arr", avg_arr(r, 1));
      out_i("avg", avg(v[i], v[j]));
    }
  for (i = 0; i < N(u); i++)
    for (j = 0; j < N(u); j++)
      out_i("uavg", (int)uavg(u[i], u[j]));       /* the sum wraps */
  for (i = 0; i < N(w); i++)
    for (j = 0; j < N(w); j++)
      out_num(wavg(w[i], w[j])), putchar('\n');
  return 0;
}
