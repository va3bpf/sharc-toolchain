/* First-fit heap allocator over the heap segment set up by crt0.asm.

   Each block starts with a one-word header holding its total size in
   words.  Free blocks also keep a pointer to the next free block in the
   word after the header, and the free list is kept in address order so
   that freeing can merge neighbours. */
#include <stdlib.h>
#include <string.h>

extern int __sharc_heap[], __sharc_heap_end[];

struct block {
  size_t size;              /* total words, including this header */
  struct block *next;       /* next free block; only valid while free */
};

static struct block *free_list;
static int initialised;

#define HEADER_WORDS 1
#define MIN_BLOCK    2      /* header plus the free-list link */

static void init(void)
{
  free_list = (struct block *)__sharc_heap;
  free_list->size = __sharc_heap_end - __sharc_heap;
  free_list->next = 0;
  initialised = 1;
}

void *malloc(size_t n)
{
  struct block **link, *b;
  size_t need = n + HEADER_WORDS;

  if (!initialised)
    init();
  if (need < MIN_BLOCK)
    need = MIN_BLOCK;
  for (link = &free_list; (b = *link) != 0; link = &b->next) {
    if (b->size < need)
      continue;
    if (b->size - need >= MIN_BLOCK) {
      /* Split, keeping the tail free. */
      struct block *rest = (struct block *)((size_t *)b + need);
      rest->size = b->size - need;
      rest->next = b->next;
      *link = rest;
      b->size = need;
    } else {
      *link = b->next;
    }
    return (size_t *)b + HEADER_WORDS;
  }
  return 0;
}

/* g21k calls free as __freeD (see string.c). */
void __freeD(void *p)
{
  struct block *b, *prev, *next;

  if (!p)
    return;
  b = (struct block *)((size_t *)p - HEADER_WORDS);
  prev = 0;
  for (next = free_list; next && next < b; next = next->next)
    prev = next;
  b->next = next;
  if (next && (size_t *)b + b->size == (size_t *)next) {
    b->size += next->size;
    b->next = next->next;
  }
  if (prev) {
    prev->next = b;
    if ((size_t *)prev + prev->size == (size_t *)b) {
      prev->size += b->size;
      prev->next = b->next;
    }
  } else {
    free_list = b;
  }
}

void free(void *p)
{
  __freeD(p);
}

void *calloc(size_t count, size_t size)
{
  size_t n = count * size;
  void *p = malloc(n);

  if (p)
    memset(p, 0, n);
  return p;
}

void *realloc(void *p, size_t n)
{
  size_t old;
  void *q;

  if (!p)
    return malloc(n);
  old = ((struct block *)((size_t *)p - HEADER_WORDS))->size - HEADER_WORDS;
  if (n <= old)
    return p;
  q = malloc(n);
  if (q) {
    memcpy(q, p, old);
    free(p);
  }
  return q;
}
