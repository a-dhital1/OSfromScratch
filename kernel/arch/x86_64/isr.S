
.section .text
.code64

.extern interrupt_handler

/*
 * Exceptions WITHOUT a hardware error code.
 */

/* Vector 0: Divide Error */
.global isr0
.type isr0, @function
isr0:
	pushq $0
	pushq $0
	jmp isr_common

/* Vector 3: Breakpoint */
.global isr3
.type isr3, @function
isr3:
	pushq $0
	pushq $3
	jmp isr_common

/* Vector 6: Invalid Opcode */
.global isr6
.type isr6, @function
isr6:
	pushq $0
	pushq $6
	jmp isr_common

/*
 * Exceptions WITH a hardware error code.
 */

/* Vector 8: Double Fault */
.global isr8
.type isr8, @function
isr8:
	pushq $8
	jmp isr_common

/* Vector 13: General Protection Fault */
.global isr13
.type isr13, @function
isr13:
	pushq $13
	jmp isr_common

/* Vector 14: Page Fault */
.global isr14
.type isr14, @function
isr14:
	pushq $14
	jmp isr_common


/*
 * Common exception handler.
 *
 * At entry:
 *   RSP -> Vector
 *          Error code
 *          RIP
 *          CS
 *          RFLAGS
 */

isr_common:
	cld

	/* Save general-purpose registers. */
	pushq %rax
	pushq %rbx
	pushq %rcx
	pushq %rdx
	pushq %rbp
	pushq %rsi
	pushq %rdi
	pushq %r8
	pushq %r9
	pushq %r10
	pushq %r11
	pushq %r12
	pushq %r13
	pushq %r14
	pushq %r15

    	/*
     	 * Preserve the interrupt frame pointer.
     	 * Align the stack before calling C.
     	*/
	movq %rsp, %r12
	andq $-16, %rsp

	/* First argument: pointer to interrupt_frame. */
	movq %r12, %rdi
	call interrupt_handler

	/* Restore original stack position. */
	movq %r12, %rsp

	/* Restore general-purpose registers. */
	popq %r15
	popq %r14
	popq %r13
	popq %r12
	popq %r11
	popq %r10
	popq %r9
	popq %r8
	popq %rdi
	popq %rsi
	popq %rbp
	popq %rdx
	popq %rcx
	popq %rbx
	popq %rax

	/* Remove vector and error code. */
	addq $16, %rsp

	/* Restore CPU execution state. */
	iretq

/*
 * Test interrupt using IST1.
 *
 * Unlike a CPU-generated exception, the INT instruction
 * does not push an error code. We therefore supply one
 * ourselves to maintain the common interrupt-frame layout.
 */
.global isr_test_ist
.type isr_test_ist, @function

isr_test_ist:
	pushq $0
	pushq $0xF1
	jmp isr_common

.section .note.GNU-stack,"",@progbits

