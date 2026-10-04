/* Single-precision float arithmetic and conversions.  (double is the same
   type on the SHARC, so it is not tested separately.) */
#include "out.h"

volatile float vals[] = { 0.0f, 1.0f, -1.0f, 0.5f, -2.5f, 3.14159265f,
                          1e-3f, -7.25f, 1e6f, 123456.789f, 1e30f, -1e-30f,
                          16777216.0f, 0.1f };
volatile int ints[] = { 0, 1, -1, 7, -12345, 16777217, 2147483647,
                        -2147483647 - 1 };
volatile unsigned uints[] = { 0, 1, 0x80000000u, 0xffffffffu, 3000000000u };

#define N(a) (int)(sizeof(a) / sizeof((a)[0]))

int main(void)
{
  int i, j;

  for (i = 0; i < N(vals); i++)
    for (j = 0; j < N(vals); j++) {
      float a = vals[i], b = vals[j];
      out_bits("add", a + b);
      out_bits("sub", a - b);
      out_bits("mul", a * b);
      if (b != 0) {
        /* SHARC division is a reciprocal approximation refined in software,
           not IEEE-exact: check the quotient to ~2^-21 relative instead. */
        float q = a / b, err = q * b - a, tol = (a < 0 ? -a : a) * 4.8e-7f;
        float aa = a < 0 ? -a : a, ab = b < 0 ? -b : b;
        if ((a == 0 || (aa > 1e-15f && aa < 1e15f)) && ab > 1e-15f && ab < 1e15f)
          out_i("div_close", err <= tol && -err <= tol);
      }
      out_i("lt", a < b);
      out_i("le", a <= b);
      out_i("eq", a == b);
    }
  for (i = 0; i < N(vals); i++) {
    float a = vals[i];
    out_bits("neg", -a);
    out_bits("abs", a < 0 ? -a : a);
    if (a > -2147483648.0f && a < 2147483648.0f) {
      out_i("toint", (int)a);           /* C: truncate toward zero */
      out_i("toint_neg", (int)-a);
    }
    if (a >= 0 && a < 4294967296.0f)
      out_u("touint", (unsigned)a);
    out_f("half", a * 0.5f);
    out_f("sq", a * a);
  }
  for (i = 0; i < N(ints); i++)
    out_bits("fromint", (float)ints[i]);
  for (i = 0; i < N(uints); i++)
    out_bits("fromuint", (float)uints[i]);
  {
    /* accumulate, as DSP code does */
    float acc = 0;
    for (i = 0; i < 100; i++)
      acc += vals[i % N(vals)] * 0.01f;
    out_f("acc", acc);
  }
  return 0;
}
