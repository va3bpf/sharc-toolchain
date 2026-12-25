/* SPDX-License-Identifier: MIT
   Copyright (c) 2026 The Open705 authors

   __sharc_start: crt0 jumps here once the stack is ready. The program's
   static initialisers run first, then main; main's result goes to exit,
   which does not come back.

   The initialisers are the functions listed in __sharc_ctors, a table
   that sharc-cc writes for each link (runtime/tools/coff21k.py ctors);
   a null pointer ends it. */
#include <stdlib.h>

typedef void (*init_fn)(void);

extern init_fn __sharc_ctors[];
extern int main(int argc, char **argv);

void __sharc_start(void)
{
  int i;

  for (i = 0; __sharc_ctors[i] != 0; i++)
    __sharc_ctors[i]();
  exit(main(0, 0));
}
