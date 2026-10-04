/* Output for differential tests: each test prints "name=value" lines, and
   tests/run.sh compares a host build against the SHARC build under
   sharcsim.  Numbers are formatted by the same code on both, so only the
   values can differ.  Avoid anything whose width legitimately differs
   between the two (char, short, long, double, sizeof). */
#ifndef OUT_H
#define OUT_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

static void out_str(const char *s)
{
  while (*s)
    putchar(*s++);
}

static void out_num(long long v)
{
  char buf[24];
  int n = 0;
  unsigned long long u = v < 0 ? 0 - (unsigned long long)v : (unsigned long long)v;

  do {
    buf[n++] = (char)('0' + (int)(u % 10));
    u /= 10;
  } while (u);
  if (v < 0)
    putchar('-');
  while (n)
    putchar(buf[--n]);
}

/* An integer result. */
static void out_i(const char *name, long long v)
{
  out_str(name);
  putchar('=');
  out_num(v);
  putchar('\n');
}

/* An unsigned long long result. */
static void out_u(const char *name, unsigned long long v)
{
  char buf[24];
  int n = 0;

  out_str(name);
  putchar('=');
  do {
    buf[n++] = (char)('0' + (int)(v % 10));
    v /= 10;
  } while (v);
  while (n)
    putchar(buf[--n]);
  putchar('\n');
}

/* A float result, to 6 significant digits (SHARC division is a reciprocal
   approximation, so the last bits may legitimately differ). */
static void out_f(const char *name, float v)
{
  int exp10 = 0;
  long long digits;

  out_str(name);
  putchar('=');
  if (v != v) {
    out_str("nan\n");
    return;
  }
  if (v < 0) {
    putchar('-');
    v = -v;
  }
  if (v == 0) {
    out_str("0\n");
    return;
  }
  if (v > 3.4028235e38f) {
    out_str("inf\n");
    return;
  }
  while (v >= 1000000.0f) {
    v /= 10.0f;
    exp10++;
  }
  while (v < 100000.0f) {
    v *= 10.0f;
    exp10--;
  }
  digits = (long long)(v + 0.5f);
  if (digits >= 1000000) {
    digits /= 10;
    exp10++;
  }
  out_num(digits);
  putchar('e');
  out_num(exp10);
  putchar('\n');
}

/* A float's exact bit pattern, for operations that must be IEEE-exact. */
static void out_bits(const char *name, float v)
{
  union { float f; unsigned u; } c;

  c.f = v;
  out_u(name, c.u);
}

#ifdef __cplusplus
}
#endif

#endif /* OUT_H */
