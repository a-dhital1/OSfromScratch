#ifndef REMSSOS_TSS_H
#define REMSSOS_TSS_H

#include <stdint.h>

/*
 * 64-bit Task State Segment.
 *
 * The CPU uses this structure for:
 * - Privilege-level stack switching.
 * - Interrupt Stack Table (IST).
 */
struct tss {
    uint32_t reserved0;

    uint64_t rsp0;
    uint64_t rsp1;
    uint64_t rsp2;

    uint64_t reserved1;

    uint64_t ist1;
    uint64_t ist2;
    uint64_t ist3;
    uint64_t ist4;
    uint64_t ist5;
    uint64_t ist6;
    uint64_t ist7;

    uint64_t reserved2;

    uint16_t reserved3;
    uint16_t io_map_base;
} __attribute__((packed));

void tss_init(void);

_Static_assert(sizeof(struct tss) == 104, "TSS must be 104 bytes");

struct tss *tss_get(void);

uint64_t tss_get_ist1(void);

uint64_t tss_get_ist1_base(void);

#endif

