/* SPDX-License-Identifier: MIT
   Copyright (c) 2026 The Open705 authors

   __sharc_ctors with no initialisers in it, for a link that does not
   make its own table (sharc-cc always makes one; see start.c). */
typedef void (*init_fn)(void);

init_fn __sharc_ctors[1] = { 0 };
