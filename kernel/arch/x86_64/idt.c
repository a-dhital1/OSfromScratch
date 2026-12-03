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
_Static_assert(sizeof(struct idt_entry) == 16,
               "IDT entry must be 16 bytes");

_Static_assert(sizeof(struct idt_pointer) == 10,
               "IDTR must be 10 bytes");

/* The IDT contains 256 entries. */
#define IDT_ENTRIES 256

static struct idt_entry idt[IDT_ENTRIES];

void interrupt_handler(void) {
	serial_write("[IDT] Breakpoint exception handled.\n");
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

	/* Configure the breakpoint exception (vector 3). */
	idt_set_gate(3, (uintptr_t)isr3, 0x8E);

	/* Configure the IDTR. */
	idtr.limit = sizeof(idt) - 1;
	idtr.base = (uint64_t)(uintptr_t)idt;

	/* Load the IDT into the CPU. */
	idt_load(&idtr);
}
