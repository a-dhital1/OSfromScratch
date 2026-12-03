#include <stdint.h>

#include <kernel/gdt.h>


struct gdt_pointer {
	uint16_t limit;
	uint64_t base;
} __attribute__((packed));

_Static_assert(sizeof(struct gdt_pointer) == 10, "GDTR must be 10 bytes");

static uint64_t gdt[] = {
	0x0000000000000000, // Null Descriptor
	0x00AF9A000000FFFF, // Kernel code descriptor
	0x00CF92000000FFFF  // Kernel data descriptor
};

_Static_assert(sizeof(gdt) == 24, "GDT must contain three 8-byte descriptors");

void gdt_load(const struct gdt_pointer *gdtr);

void gdt_init(void) {
	struct gdt_pointer gdtr;

	gdtr.limit = sizeof(gdt) - 1;
	gdtr.base = (uint64_t)(uintptr_t)gdt;

	gdt_load(&gdtr);

}
