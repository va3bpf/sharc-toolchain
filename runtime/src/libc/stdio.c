/* Unformatted output to an in-memory log.  __sharc_log holds the most
   recent characters written to stdout or stderr, one per word, wrapping
   around; __sharc_log_pos counts every character ever written, so a
   reader can tell where the log starts and whether it has wrapped. */
#include <stdio.h>

#define LOG_WORDS 1024

struct __sharc_file {
  int unused;
};

static FILE files[3];
FILE *stdin = &files[0], *stdout = &files[1], *stderr = &files[2];

int __sharc_log[LOG_WORDS];
unsigned __sharc_log_pos;

int fputc(int c, FILE *f)
{
  if (f == stdin)
    return EOF;
  __sharc_log[__sharc_log_pos % LOG_WORDS] = c;
  __sharc_log_pos++;
  return c;
}

int putchar(int c)
{
  return fputc(c, stdout);
}

int fputs(const char *s, FILE *f)
{
  for (; *s; s++)
    if (fputc(*s, f) == EOF)
      return EOF;
  return 0;
}

int puts(const char *s)
{
  if (fputs(s, stdout) == EOF)
    return EOF;
  return fputc('\n', stdout);
}

int fflush(FILE *f)
{
  return 0;
}
