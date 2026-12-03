#include <stddef.h>
#include <stdint.h>

#include <kernel/tss.h>
#include <kernel/serial.h>

/*
 * Dedicated 16 KiB stack for double-fault handling.
 *
 * The stack grows downward, so IST1 points to its top.
 */
#define DOUBLE_FAULT_STACK_SIZE (16 * 1024)

static uint8_t double_fault_stack[DOUBLE_FAULT_STACK_SIZE]
    __attribute__((aligned(16)));

/* Global TSS instance. */
static struct tss kernel_tss;

/*
 * Initialize the Task State Segment.
 */
void tss_init(void) {
	/* Start with a clean TSS. */
	for (size_t i = 0; i < sizeof(kernel_tss); i++) {
		((uint8_t *)&kernel_tss)[i] = 0;
	}

	/*
	 * Set IST1 to the top of the dedicated stack.
	 *
	 * x86-64 stacks grow downward.
	 */
	kernel_tss.ist1 = (uint64_t)(uintptr_t)(double_fault_stack + DOUBLE_FAULT_STACK_SIZE);

	/*
	 * No I/O permission bitmap is provided.
	 * Set the offset beyond the TSS limit.
	 */
	kernel_tss.io_map_base = sizeof(kernel_tss);

	serial_write("[TSS] TSS structure initialized\n");
}

struct tss *tss_get(void) {
	return &kernel_tss;
}

uint64_t tss_get_ist1(void) {
	return kernel_tss.ist1;
}

uint64_t tss_get_ist1_base(void) {
	return (uint64_t)(uintptr_t)double_fault_stack;
}
