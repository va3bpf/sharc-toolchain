/* <stdarg.h> for g21k, after GCC 2's generic gstdarg.h: arguments after
   the last named one are on the stack at ascending addresses, one word per
   int-sized argument. */
#ifndef _STDARG_H
#define _STDARG_H

typedef void *va_list;

#define __va_rounded_size(TYPE) \
  (((sizeof (TYPE) + sizeof (int) - 1) / sizeof (int)) * sizeof (int))

#define va_start(AP, LASTARG) (AP = (va_list) __builtin_next_arg ())
#define va_end(AP)
#define va_arg(AP, TYPE)                                                \
  (AP = (va_list) ((char *) (AP) + __va_rounded_size (TYPE)),           \
   *((TYPE *) (void *) ((char *) (AP) - __va_rounded_size (TYPE))))

#endif /* _STDARG_H */
