#ifndef REMSSOS_IDT_H
#define REMSSOS_IDT_H

#include <stdint.h>

/*
 * Register and CPU state saved during an interrupt.
 *
 * The field order matches the stack layout created
 * by isr.S, beginning at the current RSP.
 */
struct interrupt_frame {
	uint64_t r15;
	uint64_t r14;
	uint64_t r13;
	uint64_t r12;
	uint64_t r11;
	uint64_t r10;
	uint64_t r9;
	uint64_t r8;

	uint64_t rdi;
	uint64_t rsi;
	uint64_t rbp;
	uint64_t rdx;
	uint64_t rcx;
	uint64_t rbx;
	uint64_t rax;

	uint64_t vector;
	uint64_t error_code;

	uint64_t rip;
	uint64_t cs;
	uint64_t rflags;
};

void idt_init(void);
void isr0(void);
void isr3(void);
void isr6(void);
void isr8(void);
void isr13(void);
void isr14(void);
void interrupt_handler(struct interrupt_frame *frame);
uint8_t idt_get_ist(uint8_t vector);
void double_fault_test(void);
void isr_test_ist(void);
void idt_clear_gate(uint8_t vector);

#endif
