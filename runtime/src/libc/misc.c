/* Small <stdlib.h> functions.  Build one per object with -DL_<name>. */
#include <stdlib.h>

#ifdef L_abs
int abs(int v) { return v < 0 ? -v : v; }
#endif

#ifdef L_labs
long labs(long v) { return v < 0 ? -v : v; }
#endif
