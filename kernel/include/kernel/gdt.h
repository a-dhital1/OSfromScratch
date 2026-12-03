#ifndef REMSSOS_GDT_H
#define REMSSOS_GDT_H

#include <stdint.h>

void gdt_init(void);
uint16_t gdt_read_task_register(void);

#endif
