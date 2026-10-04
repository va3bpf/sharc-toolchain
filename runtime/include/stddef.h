/* Minimal freestanding <stddef.h> for the SHARC (g21k ABI: 32-bit char). */
#ifndef _STDDEF_H
#define _STDDEF_H

typedef unsigned long size_t;
typedef int ptrdiff_t;
#ifndef __cplusplus
typedef int wchar_t;
#endif

#ifdef __cplusplus
#define NULL 0
#else
#define NULL ((void *)0)
#endif

#define offsetof(type, member) ((size_t)&((type *)0)->member)

#endif /* _STDDEF_H */
