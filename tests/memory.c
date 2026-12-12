/* The heap allocator and string functions. */
#include "out.h"
#include <stdlib.h>
#include <string.h>

/* -1, 0 or 1: the C library only promises the sign */
static int sign(int r)
{
  return (r > 0) - (r < 0);
}

int main(void)
{
  int *blocks[20];
  int i, j, ok;
  char s[32], t[32];

  for (i = 0; i < 20; i++) {
    blocks[i] = malloc((i + 1) * 10 * sizeof(int));
    out_i("alloc", blocks[i] != 0);
    for (j = 0; j < (i + 1) * 10; j++)
      blocks[i][j] = i * 1000 + j;
  }
  for (i = 0; i < 20; i += 2)
    free(blocks[i]);
  for (i = 0; i < 20; i += 2) {
    blocks[i] = malloc((i + 1) * 5 * sizeof(int));
    for (j = 0; j < (i + 1) * 5; j++)
      blocks[i][j] = -i;
  }
  ok = 1;
  for (i = 1; i < 20; i += 2)
    for (j = 0; j < (i + 1) * 10; j++)
      if (blocks[i][j] != i * 1000 + j)
        ok = 0;
  out_i("intact", ok);
  blocks[1] = realloc(blocks[1], 1000 * sizeof(int));
  ok = 1;
  for (j = 0; j < 20; j++)
    if (blocks[1][j] != 1000 + j)
      ok = 0;
  out_i("realloc", ok);
  for (i = 0; i < 20; i++)
    free(blocks[i]);
  {
    int *big = malloc(10000 * sizeof(int));     /* only fits after coalescing */
    out_i("coalesce", big != 0);
    free(big);
  }
  {
    int *z = calloc(50, sizeof(int));
    ok = 1;
    for (j = 0; j < 50; j++)
      if (z[j])
        ok = 0;
    out_i("calloc", ok);
    free(z);
  }
  strcpy(s, "hello, sharc");
  out_i("strlen", (int)strlen(s));
  out_i("strcmp_eq", strcmp(s, "hello, sharc"));
  out_i("strcmp_lt", strcmp("abc", "abd") < 0);
  out_i("strcmp_gt", strcmp("abd", "abc") > 0);
  memcpy(t, s, 13);
  out_i("memcmp", memcmp(s, t, 13));
  memmove(s + 2, s, 10);                        /* overlapping, forward */
  out_str(s); putchar('\n');
  memmove(s, s + 2, 10);                        /* overlapping, backward */
  out_str(s); putchar('\n');
  {
    const char *h = "hello, sharc";
    out_i("strchr_at", (int)(strchr(h, 's') - h));
    out_i("strchr_none", strchr(h, 'z') == 0);
    out_i("strchr_nul", (int)(strchr(h, 0) - h));
    out_i("strncmp_eq", sign(strncmp("DIRECT  ", "DIRECTOR", 6)));
    out_i("strncmp_lt", sign(strncmp("DIRECA", "DIRECT", 6)));
    out_i("strncmp_gt", sign(strncmp("abd", "abc", 3)));
    out_i("strncmp_short", sign(strncmp("ab", "abc", 5)));
    out_i("strncmp_zero", sign(strncmp("x", "y", 0)));
  }
  memset(t, 'x', 5);
  t[5] = 0;
  out_str(t); putchar('\n');
  return 0;
}
