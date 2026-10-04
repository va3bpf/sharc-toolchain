/* Program termination.  There is nowhere to return to on the DSP, so exit
   runs the registered handlers, records the status where a debugger or
   simulator can read it, and idles forever. */
#include <stdlib.h>

#define MAX_HANDLERS 32

struct handler {
  void (*func)(void *);
  void *arg;
};

static struct handler handlers[MAX_HANDLERS];
static int n_handlers;

/* Status passed to exit; abort stores -1. */
int __sharc_exit_status;

void *__dso_handle;

/* "volatile void" is GCC 2's way of saying a function does not return. */
static volatile void halt(void)
{
  for (;;)
    asm("idle;");
}

int __cxa_atexit(void (*func)(void *), void *arg, void *dso)
{
  if (n_handlers == MAX_HANDLERS)
    return -1;
  handlers[n_handlers].func = func;
  handlers[n_handlers].arg = arg;
  n_handlers++;
  return 0;
}

int atexit(void (*func)(void))
{
  return __cxa_atexit((void (*)(void *))func, 0, 0);
}

void exit(int status)
{
  while (n_handlers > 0) {
    n_handlers--;
    handlers[n_handlers].func(handlers[n_handlers].arg);
  }
  __sharc_exit_status = status;
  halt();
}

void abort(void)
{
  __sharc_exit_status = -1;
  halt();
}
