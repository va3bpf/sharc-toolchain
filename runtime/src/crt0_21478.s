/* SPDX-License-Identifier: MIT
   Copyright (c) 2026 The Open705 authors

   Start-up of a g21k C program on the ADSP-21478. A boot kernel loads the
   program and jumps to ___sharc_entry; the kernel keeps the interrupt
   vector table, so there is none here.

   g21k's code takes some registers as given: M5, M6, M7 = 0, 1, -1 and
   M13, M14, M15 = 0, 1, -1 (constant steps), every L register 0 (no
   circular buffers), I7 the stack pointer and I6 the frame pointer. This
   sets them, then calls __sharc_start (start.c), which never returns.

   STACK_WORDS and HEAP_WORDS are the sizes of the stack and the heap in
   words; sharc-cc -mstack-size= and -mheap-size= assemble this file again
   with other values. seg_stak and seg_heap in the .ach file must hold
   them. */

#ifndef STACK_WORDS
#define STACK_WORDS 0x1f00
#endif
#ifndef HEAP_WORDS
#define HEAP_WORDS 0x2000
#endif

.global ___sharc_entry;
.global ___sharc_stack;
.global ___sharc_heap;
.global ___sharc_heap_end;
.extern ___sharc_start;

.segment /pm seg_pmco;
___sharc_entry:
		/* interrupts masked and none latched: the program enables
		   the ones it uses */
		imask=0;
		irptl=0;
		/* RND32: float results rounded to IEEE single's 32 bits */
		bit set mode1 0x10000;
		/* the constant steps */
		m5=0; m13=0;
		m6=1; m14=1;
		m7=-1; m15=-1;
		/* linear addressing in every address generator */
		l0=0; l1=0; l2=0; l3=0;
		l4=0; l5=0; l6=0; l7=0;
		l8=0; l9=0; l10=0; l11=0;
		l12=0; l13=0; l14=0; l15=0;
		/* the stack's top word; it grows down */
		i7=___sharc_stack + STACK_WORDS - 1;
		i6=i7;
		/* a call as g21k makes one: the two delay slots push the
		   caller's frame pointer (r2 after cjump) and the return
		   address */
		cjump ___sharc_start (DB);
		dm(i7,m7)=r2;
		dm(i7,m7)=pc;
		/* not reached: __sharc_start ends in exit */
___sharc_stop:	idle;
		jump ___sharc_stop;
.endseg;

.segment /dm seg_stak;
.var ___sharc_stack[STACK_WORDS];
.endseg;

/* HEAP_WORDS words: malloc (libc/malloc.c) has the space from
   ___sharc_heap up to ___sharc_heap_end, the last word */
.segment /dm seg_heap;
.var ___sharc_heap[HEAP_WORDS - 1];
.var ___sharc_heap_end;
.endseg;
