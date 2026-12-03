
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include <kernel/boot.h>
#include <kernel/framebuffer.h>
#include <kernel/serial.h>
#include <kernel/pmm.h>
#include <kernel/pmm_test.h>
#include <kernel/gdt.h>
#include <kernel/idt.h>
#include <kernel/tss.h>

static void halt(void) {
        for (;;) {
                __asm__ volatile ("hlt");
        }
}

static void print_memory_map(void) {
	const struct limine_memmap_response *map = boot_memory_map();

	if (map == NULL) {
		serial_write("[MEM] Limine did not provide a memory map\n");
		return;
	}

	uint64_t usable_bytes = 0;

	serial_write("[MEM] Physical memory map\n");
	for (uint64_t i = 0; i < map->entry_count; i++) {
		const struct limine_memmap_entry *entry = map->entries[i];

		serial_write(" base=");
		serial_write_hex(entry->base);
		serial_write(" length=");
		serial_write_hex(entry->length);
		serial_write(" type=");
		serial_write_hex(entry->type);

		if (entry->type == LIMINE_MEMMAP_USABLE) {
			usable_bytes += entry->length;
			serial_write(" (usable)");
		}

		serial_write("\n");
	}

	serial_write("[MEM] Total usable RAM: ");
	serial_write_hex(usable_bytes);
	serial_write(" bytes \n");

	serial_write("[MEM] Usable 4 KiB pages: ");
	serial_write_hex(usable_bytes / 4096);
	serial_write("\n");
}

void kmain(void) {
        /* Verify the boot protocol. */
        if (!boot_protocol_supported()) {
                halt();
        }
	
	/* Initialize Memory Map */
	if (!serial_init()) {
		halt();
	}

	serial_write("[RemSSOS] Entered kmain\n");
		
	
	/* Initialize the Global Descriptor Table. */
	serial_write("[GDT] Loading GDT...\n");
	gdt_init();
	serial_write("[GDT] GDT initialized successfully\n");

	serial_write("[TSS] IST1 stack address: ");
	serial_write_hex(tss_get_ist1());
	serial_write("\n");

	serial_write("[GDT] Task Register: ");
	serial_write_hex(gdt_read_task_register());
	serial_write("\n");

	/* Initialize the Interrupt Descriptor Table. */
	serial_write("[IDT] Loading IDT...\n");
	idt_init();
	serial_write("[IDT] IDT initialized successfully\n");
	serial_write("[IDT] Double Fault IST index: ");
	serial_write_hex(idt_get_ist(8));
	serial_write("\n");

	serial_write("[IDT] Triggering IST stack test...\n");

	__asm__ volatile ("int $0xF1");

	serial_write("[IDT] Returned from IST test\n");
	serial_write("[IDT] Starting genuine Double Fault test...\n");
	double_fault_test();

	/* Print physical memory map. */
	print_memory_map();

	/* Retrieve Higher Half Direct Map information. */
	const struct limine_hhdm_response *hhdm = boot_hhdm();

	if (hhdm == NULL) {
		serial_write("[MEM] Limine did not provide an HHDM response\n");
		halt();
	}

	serial_write("[MEM] HHDM offset: ");
	serial_write_hex(hhdm->offset);
	serial_write("\n");

	/* Initialize Physical Memory Manager */
	if (!pmm_init(boot_memory_map(), hhdm->offset)) {
		serial_write("[PMM] Initialization failed\n");
		halt();
	}
	
	/* Tests to see if frames are allocated once the PMM is initialized */
	if (!test_pmm(hhdm->offset)) {
		halt();
	}

        /* Ensure a framebuffer is available. */
        uint64_t count = boot_framebuffer_count();

        if (count == 0) {
                halt();
        }

        /* Draw to each available framebuffer. */
        for (uint64_t i = 0; i < count; i++) {
                struct limine_framebuffer *fb = boot_framebuffer(i);

                if (!framebuffer_supported(fb)) {
                        halt();
                }

                framebuffer_pattern(fb);
        }

        halt();
}

