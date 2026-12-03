.section .text
.global gdt_load
.type gdt_load, @function

gdt_load:
	# Load the new Global Descriptor Table.
	# RDI contains the address of the GDTR structure.
	lgdt (%rdi)

	# Reload CS using a far return.
	leaq 1f(%rip), %rax
	pushq $0x08
	pushq %rax
	lretq

1:
	# Reload the data segment registers.
	movw $0x10, %ax
	movw %ax, %ds
	movw %ax, %es
	movw %ax, %ss

	ret

.size gdt_load, . - gdt_load

.global tss_load
.type tss_load, @function

tss_load:
	movw $0x18, %ax
	ltr %ax
	ret

.size tss_load, . - tss_load
