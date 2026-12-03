#include <stdint.h>
#include <stddef.h>

#include <kernel/idt.h>
#include <kernel/serial.h>

/*
 * One IDT gate descriptor.
 *
 * Each entry is 16 bytes in x86-64.
 */
struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t reserved;
} __attribute__((packed));

/*
 * IDT register structure (IDTR).
 *
 * Limit: 16 bits
 * Base:  64 bits
 */
struct idt_pointer {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

/* Verify structure sizes at compile time. */
_Static_assert(sizeof(struct idt_entry) == 16, "IDT entry must be 16 bytes");

_Static_assert(sizeof(struct idt_pointer) == 10, "IDTR must be 10 bytes");

/* The IDT contains 256 entries. */
#define IDT_ENTRIES 256

static struct idt_entry idt[IDT_ENTRIES];

static const char *exception_name(uint64_t vector) {
	switch (vector) {
		case 0:  return "Divide Error";
		case 3:  return "Breakpoint";
		case 6:  return "Invalid Opcode";
		case 8:  return "Double Fault";
		case 13: return "General Protection Fault";
		case 14: return "Page Fault";
		default: return "Unknown Exception";
	}
}

static inline uint64_t read_cr2(void) {
	uint64_t address;

	__asm__ volatile (
		"mov %%cr2, %0"
		: "=r"(address)
	);

	return address;
}

void interrupt_handler(struct interrupt_frame *frame) {
	serial_write("\n[EXCEPTION] ");
	serial_write(exception_name(frame->vector));
	serial_write("\n");

	serial_write("[EXCEPTION] Vector: ");
	serial_write_hex(frame->vector);
	serial_write("\n");

	serial_write("[EXCEPTION] Error code: ");
	serial_write_hex(frame->error_code);
	serial_write("\n");

	serial_write("[EXCEPTION] Instruction pointer: ");
	serial_write_hex(frame->rip);
	serial_write("\n");

	/* Page faults provide additional information through CR2. */
	if (frame->vector == 14) {
		serial_write("[EXCEPTION] Faulting virtual address: ");
		serial_write_hex(read_cr2());
		serial_write("\n");
	}

	/*
	 * Breakpoints are recoverable.
	 * Other exceptions are fatal for now.
	*/
	if (frame->vector == 3) {
		return;
	}

	serial_write("[EXCEPTION] Fatal exception. Halting CPU.\n");

	for (;;) {
		__asm__ volatile ("cli; hlt");
	}
}

/*
 * Configure one IDT gate.
 *
 * vector  : Interrupt vector number (0-255)
 * handler : Address of the interrupt handler
 * flags   : Gate attributes (e.g. 0x8E)
 */
static void idt_set_gate(
	uint8_t vector,
	uintptr_t handler,
	uint8_t flags
) {
	struct idt_entry *entry = &idt[vector];

	entry->offset_low  = handler & 0xFFFF;
	entry->selector    = 0x08;
	entry->ist         = 0;
	entry->type_attr   = flags;
	entry->offset_mid  = (handler >> 16) & 0xFFFF;
	entry->offset_high = (handler >> 32) & 0xFFFFFFFF;
	entry->reserved    = 0;
}

void idt_load(const struct idt_pointer *idtr);

/*
 * Initialize and load the Interrupt Descriptor Table.
 */
void idt_init(void) {
	struct idt_pointer idtr;

	idt_set_gate(0,  (uintptr_t)isr0,  0x8E);
	idt_set_gate(3,  (uintptr_t)isr3,  0x8E);
	idt_set_gate(6,  (uintptr_t)isr6,  0x8E);
	idt_set_gate(8,  (uintptr_t)isr8,  0x8E);
	idt_set_gate(13, (uintptr_t)isr13, 0x8E);
	idt_set_gate(14, (uintptr_t)isr14, 0x8E);

	idtr.limit = sizeof(idt) - 1;
	idtr.base = (uint64_t)(uintptr_t)idt;

	idt_load(&idtr);
}

_Static_assert(offsetof(struct interrupt_frame, r15) == 0, "Incorrect R15 offset");

_Static_assert(offsetof(struct interrupt_frame, vector) == 120, "Incorrect vector offset");

_Static_assert(offsetof(struct interrupt_frame, error_code) == 128, "Incorrect error code offset");

_Static_assert(offsetof(struct interrupt_frame, rip) == 136, "Incorrect RIP offset");

_Static_assert(offsetof(struct interrupt_frame, rflags) == 152, "Incorrect RFLAGS offset");

_Static_assert(sizeof(struct interrupt_frame) == 160, "Incorrect interrupt frame size");
