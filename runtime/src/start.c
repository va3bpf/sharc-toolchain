/* C entry point, called from crt0.asm with the stack set up. */
#include <stdlib.h>

typedef void (*__sharc_pfv)(void);

/* Static initialisers (the __sti__* functions the EDG front end emits),
   collected at link time by coff21k.py; null-terminated. */
extern __sharc_pfv __sharc_ctors[];

extern int main(int argc, char **argv);

void __sharc_start(void)
{
  __sharc_pfv *p;

  for (p = __sharc_ctors; *p; p++)
    (*p)();
  exit(main(0, 0));
}
