/* sharc-cc: -std=c11 */
/* C99/C11 through EDG (sharc-cc -std=c11): what ported C99 code uses.
   run.sh passes the flags in the first line's comment to sharc-cc. */
#include "out.h"
#include <stdint.h>
#include <string.h>

typedef _Bool bool;

struct pt { int x, y; };
struct cfg { int mode; struct pt p; int taps[4]; };

// a C++ comment
static inline int clip(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static const struct cfg cfgs[] = {
  [2] = { .mode = 7, .p = { .y = 5 }, .taps = { [3] = 9 } },
  [0] = { .mode = 1, .taps = { 1, 2 } },
};
_Static_assert(sizeof cfgs / sizeof cfgs[0] == 3, "three");

static int sum(const int *v, int n)
{
  int s = 0;
  for (int i = 0; i < n; i++)
    s += v[i];
  return s;
}

/* a 48-bit sync word in a 64-bit shift register, as DMR receivers do */
static int hunt(const uint_least8_t *bits, int n, uint64_t sync)
{
  uint64_t sh = 0;
  for (int i = 0; i < n; i++) {
    sh = (sh << 1 | bits[i]) & 0xFFFFFFFFFFFFull;
    if (sh == sync)
      return i;
  }
  return -1;
}

int main(void)
{
  int v[] = { 3, -4, 5, 100 };
  out_i("sum", sum(v, 4));
  for (int i = 0; i < 3; i++) {
    const struct cfg *c = &cfgs[i];
    out_i("mode", c->mode);
    out_i("y", c->p.y);
    out_i("taps", sum(c->taps, 4));
  }
  struct pt q = (struct pt){ .x = 4, .y = -2 };
  out_i("q", q.x * 10 + q.y);
  bool b = 7;                           /* _Bool: any non-zero is 1 */
  out_i("bool", b);
  out_i("clip", clip(1000, -5, 99) + clip(-1000, -5, 99));

  uint64_t sync = 0x755FD7DF75F7ull;
  uint_least8_t bits[80];
  memset(bits, 0, sizeof bits);
  for (int i = 0; i < 48; i++)
    bits[20 + i] = (uint_least8_t)(sync >> (47 - i) & 1);
  out_i("hunt", hunt(bits, 80, sync));
  return 0;
}
