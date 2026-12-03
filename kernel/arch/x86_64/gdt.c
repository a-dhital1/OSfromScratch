#include <stdint.h>
#include <stddef.h>

#include <kernel/gdt.h>
#include <kernel/tss.h>

struct gdt_pointer {
	uint16_t limit;
	uint64_t base;
} __attribute__((packed));

_Static_assert(sizeof(struct gdt_pointer) == 10, "GDTR must be 10 bytes");

void tss_load(void);

static uint64_t gdt[5] __attribute__((aligned(16))) = {
	0x0000000000000000, // Null Descriptor
	0x00AF9A000000FFFF, // Kernel code descriptor
	0x00CF92000000FFFF, // Kernel data descriptor
	0x0000000000000000, // TSS descriptor (low)
	0x0000000000000000  // TSS descriptor (high)
};

_Static_assert(sizeof(gdt) == 40, "GDT must contain five sentries");

void gdt_load(const struct gdt_pointer *gdtr);

/*
 * Install a 64-bit TSS descriptor into GDT entries 3 and 4.
 */
static void gdt_set_tss(uint64_t base, uint32_t limit) {
	uint64_t low = 0;
	uint64_t high = 0;

	low |= (limit & 0xFFFF);
	low |= (base & 0xFFFFFF) << 16;
	low |= (uint64_t)0x89 << 40;
	low |= ((uint64_t)(limit >> 16) & 0xF) << 48;
	low |= ((base >> 24) & 0xFF) << 56;

	high = base >> 32;

	gdt[3] = low;
	gdt[4] = high;
}

void gdt_init(void) {
	struct gdt_pointer gdtr;

	/* Initialize the TSS and its dedicated stack. */
	tss_init();

	/* Populate the TSS descriptor. */
	struct tss *tss = tss_get();

	gdt_set_tss((uint64_t)(uintptr_t)tss, sizeof(struct tss) - 1);

	/* Load the expanded GDT. */
	gdtr.limit = sizeof(gdt) - 1;
	gdtr.base = (uint64_t)(uintptr_t)gdt;

	gdt_load(&gdtr);

	/* Activate the TSS. */
	tss_load();
}

uint16_t gdt_read_task_register(void) {
	uint16_t selector;

	__asm__ volatile (
		"str %0"
		: "=r"(selector)
	);

	return selector;
}
