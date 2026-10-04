/* 32-bit integer arithmetic. */
#include "out.h"

volatile int vals[] = { 0, 1, -1, 7, -7, 100, -100, 12345, -12345,
                        2147483647, -2147483647 - 1, 65536, 3 };
volatile unsigned uvals[] = { 0, 1, 2, 7, 100, 0x80000000u, 0xffffffffu,
                              123456789u, 0xdeadbeefu };
volatile int shifts[] = { 0, 1, 5, 16, 31 };

#define N(a) (int)(sizeof(a) / sizeof((a)[0]))

int main(void)
{
  int i, j;

  for (i = 0; i < N(vals); i++)
    for (j = 0; j < N(vals); j++) {
      int a = vals[i], b = vals[j];
      out_i("add", a + (unsigned)b);
      out_i("sub", (int)((unsigned)a - (unsigned)b));
      out_i("mul", (int)((unsigned)a * (unsigned)b));
      out_i("lt", a < b);
      out_i("eq", a == b);
      out_i("and", a & b);
      out_i("or", a | b);
      out_i("xor", a ^ b);
      if (b != 0 && !(a == -2147483647 - 1 && b == -1)) {
        out_i("div", a / b);
        out_i("mod", a % b);
      }
    }
  for (i = 0; i < N(uvals); i++)
    for (j = 0; j < N(uvals); j++) {
      unsigned a = uvals[i], b = uvals[j];
      out_u("umul", a * b);
      out_i("ult", a < b);
      if (b != 0) {
        out_u("udiv", a / b);
        out_u("umod", a % b);
      }
    }
  for (i = 0; i < N(vals); i++)
    for (j = 0; j < N(shifts); j++) {
      out_i("shl", (int)((unsigned)vals[i] << shifts[j]));
      out_i("sar", vals[i] >> shifts[j]);
      out_u("shr", (unsigned)vals[i] >> shifts[j]);
    }
  for (i = 0; i < N(vals); i++) {
    int a = vals[i];
    out_i("neg", (int)(0u - (unsigned)a));
    out_i("not", ~a);
    out_i("lnot", !a);
    out_i("abs", a < 0 && a != -2147483647 - 1 ? -a : a);
    out_i("div3", a / 3);
    out_i("mod3", a % 3);
    out_i("div16", a / 16);
    out_i("mul10", (int)((unsigned)a * 10u));
  }
  return 0;
}
