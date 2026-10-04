/* 64-bit (long long) arithmetic and conversions. */
#include "out.h"

volatile long long vals[] = { 0, 1, -1, 7, -7, 4294967296LL, -4294967296LL,
                              4294967295LL, 1234567890123LL, -987654321987LL,
                              9223372036854775807LL, -9223372036854775807LL - 1,
                              0x100000001LL };
volatile int shifts[] = { 0, 1, 31, 32, 33, 63 };
volatile int ints[] = { 0, 5, -5, 2147483647, -2147483647 - 1 };
volatile float floats[] = { 0.0f, 1.5f, -1.5f, 1e10f, -1e10f, 4294967296.0f, 123456.0f };

#define N(a) (int)(sizeof(a) / sizeof((a)[0]))

int main(void)
{
  int i, j;

  for (i = 0; i < N(vals); i++)
    for (j = 0; j < N(vals); j++) {
      long long a = vals[i], b = vals[j];
      unsigned long long ua = a, ub = b;
      out_u("add", ua + ub);
      out_u("sub", ua - ub);
      out_u("mul", ua * ub);
      out_i("lt", a < b);
      out_i("ult", ua < ub);
      out_i("eq", a == b);
      out_u("and", ua & ub);
      out_u("or", ua | ub);
      out_u("xor", ua ^ ub);
      if (b != 0 && !(a == -9223372036854775807LL - 1 && b == -1)) {
        out_i("div", a / b);
        out_i("mod", a % b);
      }
      if (ub != 0) {
        out_u("udiv", ua / ub);
        out_u("umod", ua % ub);
      }
    }
  for (i = 0; i < N(vals); i++) {
    for (j = 0; j < N(shifts); j++) {
      out_u("shl", (unsigned long long)vals[i] << shifts[j]);
      out_i("sar", vals[i] >> shifts[j]);
      out_u("shr", (unsigned long long)vals[i] >> shifts[j]);
    }
    out_u("neg", 0 - (unsigned long long)vals[i]);
    out_i("toint", (int)(unsigned)(unsigned long long)vals[i]);
    out_f("tofloat", (float)vals[i]);
    out_f("utofloat", (float)(unsigned long long)vals[i]);
  }
  for (i = 0; i < N(ints); i++) {
    out_i("sext", (long long)ints[i]);
    out_u("zext", (unsigned long long)(unsigned)ints[i]);
    out_i("widemul", (long long)ints[i] * ints[i]);
  }
  for (i = 0; i < N(floats); i++) {
    out_i("fix", (long long)floats[i]);
    if (floats[i] >= 0)
      out_u("ufix", (unsigned long long)floats[i]);
  }
  return 0;
}
