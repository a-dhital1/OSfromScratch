
.section .text
.code64

.global isr3
.type isr3, @function

.extern interrupt_handler

/*
 * Interrupt Service Routine for:
 * Breakpoint Exception (#BP), vector 3.
 *
 * Breakpoint exceptions do not push an error code.
 */
isr3:
    pushq $0              # Dummy error code
    pushq $3              # Interrupt vector
    jmp isr_common

/*
 * Common interrupt handling code.
 */
isr_common:
    cld                   # Clear direction flag for C code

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
     * Save the current stack position in R12.
     * Align RSP to 16 bytes before calling C.
     */
    movq %rsp, %r12
    andq $-16, %rsp

    /* Call the C-level interrupt handler. */
    call interrupt_handler

    /* Restore the original stack position. */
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

    /*
     * Remove:
     * 8 bytes: interrupt vector
     * 8 bytes: error code
     */
    addq $16, %rsp

    /* Restore CPU execution state. */
    iretq

.size isr3, . - isr3

.section .note.GNU-stack,"",@progbits

