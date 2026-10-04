/* Minimal <stdio.h> for the SHARC runtime.  There is no console: output
   goes to an in-memory log (__sharc_log, see stdio.c) that a debugger or
   simulator can read.  Only unformatted output is implemented so far;
   printf and fprintf are declared but not yet provided. */
#ifndef _STDIO_H
#define _STDIO_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct __sharc_file FILE;
extern FILE *stdin, *stdout, *stderr;

#define EOF (-1)

int putchar(int c);
int fputc(int c, FILE *f);
int puts(const char *s);
int fputs(const char *s, FILE *f);
int fflush(FILE *f);
int printf(const char *format, ...);
int fprintf(FILE *f, const char *format, ...);

#ifdef __cplusplus
}
#endif

#endif /* _STDIO_H */
