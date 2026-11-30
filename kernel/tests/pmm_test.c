#include <kernel/pmm_test.h>

#include <stdint.h>

#include <kernel/serial.h>
#include <kernel/pmm.h>

bool test_pmm(uint64_t hhdm_offset) {
	/* Test Page Allocation */
	uint64_t physical;
	if (!pmm_alloc_page(&physical)) {
		serial_write("[PMM] ALLOCATION failed\n");
		return false;
	}

	serial_write("[PMM] Allocated physical frame ");
	serial_write_hex(physical);
	serial_write("\n");
	
	/* Test by allocating one frame, write to frame, read from frame, and free frame */
	volatile uint64_t *word = (volatile uint64_t *)(uintptr_t)(hhdm_offset + physical);

	const uint64_t pattern = UINT64_C(0x1122334455667788);
	*word = pattern;
	uint64_t readback = *word;

	if (!pmm_free_page(physical) || readback != pattern) {
		serial_write("[PMM] Page test failed\n");
		return false;
	}
	serial_write("[PMM] Page write, read, and free passed\n");

	/* Test by allocating two frames, write to both frame, read from both frames,
	   free one frame, reallocated freed frame, read new write, free both frames. */
	uint64_t first_physical;
	uint64_t second_physical;
	if (!pmm_alloc_page(&first_physical) || !pmm_alloc_page(&second_physical) || first_physical == second_physical) {
		serial_write("[PMM] Could not allocate two distinct frames\n");
		return false;
	}
	
	volatile uint64_t *first_word = (volatile uint64_t *)(uintptr_t)(hhdm_offset + first_physical);
	volatile uint64_t *second_word = (volatile uint64_t *)(uintptr_t)(hhdm_offset + second_physical);

	const uint64_t first_pattern = UINT64_C(0x1122334455667788);
	const uint64_t second_pattern = UINT64_C(0x2233445566778899);

	*first_word = first_pattern;
	*second_word = second_pattern;

	if (*first_word != first_pattern || *second_word != second_pattern) {
		serial_write("[PMM] Two-frame readback failed\n");
		return false;
	}

	uint64_t reused_physical;
	if (!pmm_free_page(first_physical) || !pmm_alloc_page(&reused_physical) || reused_physical != first_physical) {
		serial_write("[PMM] Frame reuse test failed\n");
		return false;
	}

	const uint64_t reused_pattern = UINT64_C(0xAABBCCDDEEFF0011);
	*first_word = reused_pattern;

	if (*first_word != reused_pattern || *second_word != second_pattern) {
		serial_write("[PMM] Readback after frame reuse failed\n");
		return false;
	}

	if (!pmm_free_page(reused_physical) || !pmm_free_page(second_physical)) {
		serial_write("[PMM] Final frame cleanup failed\n");
		return false;
	}

	serial_write("[PMM] Two-frame allocation, readback, and reuse passed\n");
	return true;
}
