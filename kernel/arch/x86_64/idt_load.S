.section .text
.code64

.global idt_load
.type idt_load, @function

/*
 * Load the Interrupt Descriptor Table.
 *
 * RDI contains the address of the IDTR structure.
 */
idt_load:
	lidt (%rdi)
	ret

.size idt_load, . - idt_load

.section .note.GNU-stack,"",@progbits
