/* SPDX-License-Identifier: MIT
   Copyright (c) 2026 The Open705 authors

   exit, abort, atexit and __cxa_atexit for a program with nothing to
   return to. exit calls the functions registered with atexit and
   __cxa_atexit, the last one first, then stops the core in an idle loop.
   The status is left in __sharc_exit_status for a debugger or simulator
   to read: exit's argument, or -1 after abort.

   __cxa_atexit is how EDG's C++ registers the destructors of static
   objects; __dso_handle is the "shared object" it passes, here the only
   one. */
#include <stdlib.h>

#define ATEXIT_SLOTS 32

/* One registered function: either kind, the other one null */
struct at_exit {
  void (*plain)(void);                  /* from atexit */
  void (*with_arg)(void *);             /* from __cxa_atexit, with arg */
  void *arg;
};

static struct at_exit at_exit_list[ATEXIT_SLOTS];
static int at_exit_count;

int __sharc_exit_status;
void *__dso_handle;

static int at_exit_add(void (*plain)(void), void (*with_arg)(void *), void *arg)
{
  struct at_exit *e;

  if (at_exit_count >= ATEXIT_SLOTS)
    return -1;
  e = &at_exit_list[at_exit_count++];
  e->plain = plain;
  e->with_arg = with_arg;
  e->arg = arg;
  return 0;
}

/* "volatile void": GCC 2 for a function that does not return, which
   exit and abort must not either */
static volatile void stop(int status)
{
  __sharc_exit_status = status;
  for (;;)
    asm volatile("idle;");
}

int atexit(void (*func)(void))
{
  return at_exit_add(func, 0, 0);
}

int __cxa_atexit(void (*func)(void *), void *arg, void *dso)
{
  return at_exit_add(0, func, arg);
}

void exit(int status)
{
  /* taken off the list before the call: a function that calls exit
     itself does not run again */
  while (at_exit_count > 0) {
    struct at_exit *e = &at_exit_list[--at_exit_count];

    if (e->plain)
      e->plain();
    else
      e->with_arg(e->arg);
  }
  stop(status);
}

void abort(void)
{
  stop(-1);
}
