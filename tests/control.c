/* Control flow, calls, structs, pointers. */
#include "out.h"
#include <stdarg.h>

struct point { int x, y; };
struct big { int v[9]; };

static struct point mkpoint(int x, int y) { struct point p; p.x = x; p.y = y; return p; }
static int dot(struct point a, struct point b) { return a.x * b.x + a.y * b.y; }
static struct big fill(int base) { struct big b; int i; for (i = 0; i < 9; i++) b.v[i] = base + i; return b; }
static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
static int ack(int m, int n) { return m == 0 ? n + 1 : n == 0 ? ack(m - 1, 1) : ack(m - 1, ack(m, n - 1)); }
static int twice(int x) { return 2 * x; }
static int square(int x) { return x * x; }
static int apply(int (*f)(int), int x) { return f(x); }

static int sum_ints(int n, ...)
{
  va_list ap;
  int s = 0;

  va_start(ap, n);
  while (n--)
    s += va_arg(ap, int);
  va_end(ap);
  return s;
}

static int classify(int x)
{
  switch (x) {                  /* dense: a jump table */
  case 0: return 10;
  case 1: return 11;
  case 2: return 12;
  case 3: return 13;
  case 4: return 14;
  case 5: return 15;
  case 6: return 16;
  case 7: return 17;
  default: return -1;
  }
}

static int sparse(int x)
{
  switch (x) {
  case -1000: return 1;
  case 7: return 2;
  case 99999: return 3;
  default: return 0;
  }
}

struct flags { unsigned a : 3; unsigned b : 5; int c : 4; };

volatile int n10 = 10;

int main(void)
{
  int i, j, s;
  int grid[4][5];
  int (*fns[2])(int) = { twice, square };
  static int counter;
  struct big b;
  struct flags f;

  out_i("dot", dot(mkpoint(3, 4), mkpoint(-5, 6)));
  b = fill(100);
  out_i("big0", b.v[0]);
  out_i("big8", b.v[8]);
  out_i("fib", fib(15));
  out_i("ack", ack(2, 3));
  for (i = 0; i < 2; i++)
    out_i("fnptr", apply(fns[i], 7));
  out_i("varargs", sum_ints(5, 1, 2, 3, 4, 5));
  for (i = -2; i < 10; i++)
    out_i("switch", classify(i));
  out_i("sparse1", sparse(-1000));
  out_i("sparse2", sparse(99999));
  out_i("sparse3", sparse(8));
  for (i = 0; i < 4; i++)
    for (j = 0; j < 5; j++)
      grid[i][j] = i * 10 + j;
  s = 0;
  for (i = 0; i < 4; i++)
    for (j = 0; j < 5; j++)
      s += grid[i][j] * (j + 1);
  out_i("grid", s);
  {
    int *p = &grid[1][2], *q = &grid[3][4];
    out_i("ptrdiff", (int)(q - p));
    out_i("ptrval", *(p + 5));
  }
  s = 0;
  for (i = 0; i < n10; i++) {
    if (i == 3)
      continue;
    if (i == 8)
      break;
    s += i;
  }
  out_i("loop", s);
  i = 0;
  s = 0;
again:
  s += i++;
  if (i < 5)
    goto again;
  out_i("goto", s);
  i = 0;
  do
    counter += 2;
  while (++i < 3);
  out_i("static", counter);
  f.a = 5; f.b = 17; f.c = -3;
  out_i("bf_a", f.a);
  out_i("bf_b", f.b);
  out_i("bf_c", f.c);
  f.a += 4;
  out_i("bf_wrap", f.a);
  out_i("ternary", n10 > 5 ? n10 * 2 : -n10);
  out_i("comma", (i = 3, i * 7));
  return 0;
}
