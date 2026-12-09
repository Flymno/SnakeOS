/* The bootloader will look at this image and start execution at the symbol
   designated as the entry point. */
ENTRY(_start)
OUTPUT_FORMAT("elf64-x86-64")
OUTPUT_ARCH(i386:x86-64)
/* Tell where the various sections of the object files will be put in the final
   kernel image. */

PHDRS
{
    boot PT_LOAD FLAGS(5);  /* RX */
	bootdata PT_LOAD FLAGS(6);  /* RW */
    text PT_LOAD FLAGS(5);  /* RX */
    ro PT_LOAD FLAGS(4);    /* R  */
    data PT_LOAD FLAGS(6);  /* RW */
}

SECTIONS
{
	. = 0x00100000;

	.bootstrap.text BLOCK(4K) : ALIGN(4K)
	{
		*(.multiboot2)
		*(.bootstrap.text)
	} :boot
 
	.bootstrap.bss BLOCK(4K) : ALIGN(4K)
	{
		*(.bootstrap.bss)
	} :bootdata

	.bootstrap.data BLOCK(4K) : ALIGN(4K)
	{
		*(.bootstrap.data)
	} :bootdata
	
	KERNEL_PHYS_BASE = 0x00200000;
	KERNEL_VIRT_BASE = 0xFFFFFFFF80000000;
	KERNEL_OFFSET = KERNEL_VIRT_BASE - KERNEL_PHYS_BASE;

	. = KERNEL_VIRT_BASE;

	_vStart = .;
	_physStart = . - KERNEL_OFFSET;

	.text ALIGN(4K) : AT (ADDR (.text) - KERNEL_OFFSET)
	{
		_textStart = .;
		_physTextStart = . - KERNEL_OFFSET;
		*(.text .taxt.*)
		_textEnd = .;
	} :text

	.rodata ALIGN(4K) : AT (ADDR (.rodata) - KERNEL_OFFSET)
	{
		_roStart = .;
		_physRoStart = . - KERNEL_OFFSET;
		*(.rodata .rodata.*)
		_roEnd = .;
	} :ro
 
	
	.data ALIGN(4K) : AT (ADDR (.data) - KERNEL_OFFSET)
	{
		_dataStart = .;
		_physDataStart = . - KERNEL_OFFSET;
		*(.data .data.*)
	} :data

	.bss ALIGN(4K) : AT (ADDR (.bss) - KERNEL_OFFSET)
	{
		*(COMMON)
		*(.bss .bss.*)
		. = ALIGN(4K);
	} :data

	_dataEnd = .;
	_vEnd = .;

	.debug_info     0 : { *(.debug_info .gnu.linkonce.wi.*) }
    .debug_abbrev   0 : { *(.debug_abbrev) }
    .debug_line     0 : { *(.debug_line .debug_line.* .debug_line_end) }
    .debug_frame    0 : { *(.debug_frame) }
    .debug_str      0 : { *(.debug_str) }
    .debug_loc      0 : { *(.debug_loc) }
    .debug_loclists 0 : { *(.debug_loclists) }
    .debug_ranges   0 : { *(.debug_ranges) }
    .debug_rnglists 0 : { *(.debug_rnglists) }
    .debug_aranges  0 : { *(.debug_aranges) }
    .debug_macro    0 : { *(.debug_macro) }
}