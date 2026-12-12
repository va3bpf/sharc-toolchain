/* String and memory functions.  Build one per object with -DL_<name>.
   On the SHARC every char is a 32-bit word, so these move whole words.

   g21k renames calls to these functions after their pointer arguments'
   memory spaces (D for data memory, P for program memory), so a call to
   memset on an ordinary pointer goes to __memsetD.  Each function is
   defined under that name, with the plain name kept for taking its
   address.  Program-memory (P) variants are not provided yet. */
#include <string.h>

#ifdef L_memcpy
void *__memcpyDD(void *dst, const void *src, size_t n)
{
  char *d = dst;
  const char *s = src;

  while (n--)
    *d++ = *s++;
  return dst;
}

void *memcpy(void *dst, const void *src, size_t n)
{
  return __memcpyDD(dst, src, n);
}
#endif

#ifdef L_memmove
void *__memmoveDD(void *dst, const void *src, size_t n)
{
  char *d = dst;
  const char *s = src;

  if (d < s) {
    while (n--)
      *d++ = *s++;
  } else {
    d += n;
    s += n;
    while (n--)
      *--d = *--s;
  }
  return dst;
}

void *memmove(void *dst, const void *src, size_t n)
{
  return __memmoveDD(dst, src, n);
}
#endif

#ifdef L_memset
void *__memsetD(void *dst, int c, size_t n)
{
  char *d = dst;

  while (n--)
    *d++ = (char)c;
  return dst;
}

void *memset(void *dst, int c, size_t n)
{
  return __memsetD(dst, c, n);
}
#endif

#ifdef L_memcmp
int __memcmpDD(const void *a, const void *b, size_t n)
{
  const unsigned char *p = a, *q = b;

  for (; n; n--, p++, q++)
    if (*p != *q)
      return *p < *q ? -1 : 1;
  return 0;
}

int memcmp(const void *a, const void *b, size_t n)
{
  return __memcmpDD(a, b, n);
}
#endif

#ifdef L_strlen
size_t __strlenD(const char *s)
{
  const char *p = s;

  while (*p)
    p++;
  return p - s;
}

size_t strlen(const char *s)
{
  return __strlenD(s);
}
#endif

#ifdef L_strcmp
int __strcmpDD(const char *a, const char *b)
{
  for (; *a && *a == *b; a++, b++)
    ;
  return *(const unsigned char *)a < *(const unsigned char *)b ? -1
       : *(const unsigned char *)a > *(const unsigned char *)b;
}

int strcmp(const char *a, const char *b)
{
  return __strcmpDD(a, b);
}
#endif

#ifdef L_strcpy
char *__strcpyDD(char *dst, const char *src)
{
  char *d = dst;

  while ((*d++ = *src++) != 0)
    ;
  return dst;
}

char *strcpy(char *dst, const char *src)
{
  return __strcpyDD(dst, src);
}
#endif

#ifdef L_strchr
/* the first c in s (its terminating 0 counts: c 0 finds it); 0 if none */
char *__strchrD(const char *s, int c)
{
  for (;; s++) {
    if (*s == (char)c)
      return (char *)s;
    if (*s == 0)
      return 0;
  }
}

char *strchr(const char *s, int c)
{
  return __strchrD(s, c);
}
#endif

#ifdef L_strncmp
/* strcmp over at most n characters */
int __strncmpDD(const char *a, const char *b, size_t n)
{
  for (; n > 1 && *a && *a == *b; n--, a++, b++)
    ;
  if (n == 0)
    return 0;
  return *(const unsigned char *)a < *(const unsigned char *)b ? -1
       : *(const unsigned char *)a > *(const unsigned char *)b;
}

int strncmp(const char *a, const char *b, size_t n)
{
  return __strncmpDD(a, b, n);
}
#endif
