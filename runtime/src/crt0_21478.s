/* C runtime start-up for g21k programs on the ADSP-21478, entered from a
   boot kernel at ___sharc_entry.  There is no reset vector here: the
   kernel owns the interrupt vector table.

   Sets up the registers that g21k-generated code treats as fixed, points the
   stack at seg_stak, and calls __sharc_start (start.c), which runs static
   initialisers and main. */

/* The stack and the heap, in words: sharc-cc -mstack-size= and
   -mheap-size= build this file again with others.  The .ach file's
   seg_stak and seg_heap must be at least this long. */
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
		/* No interrupts: a program that wants them sets them up. */
		imask=0;
		irptl=0;
		/* Round floating-point results to 32 bits (IEEE single). */
		bit set mode1 0x10000;
		/* g21k reserves these modify registers as constants. */
		m5=0; m6=1; m7=-1;
		m13=0; m14=1; m15=-1;
		/* All address generators are used linearly. */
		l0=0; l1=0; l2=0; l3=0; l4=0; l5=0; l6=0; l7=0;
		l8=0; l9=0; l10=0; l11=0; l12=0; l13=0; l14=0; l15=0;
		/* The stack grows down from the top of seg_stak; i7 is the stack
		   pointer and i6 the frame pointer. */
		i7=___sharc_stack + STACK_WORDS - 1;
		i6=i7;
		cjump ___sharc_start (DB);
		dm(i7,m7)=r2;
		dm(i7,m7)=pc;
___sharc_halt:	idle;
		jump ___sharc_halt;
.endseg;

/* Sizes: STACK_WORDS and HEAP_WORDS, above. */
.segment /dm seg_stak;
.var ___sharc_stack[STACK_WORDS];
.endseg;

.segment /dm seg_heap;
.var ___sharc_heap[HEAP_WORDS - 1];
.var ___sharc_heap_end;
.endseg;
