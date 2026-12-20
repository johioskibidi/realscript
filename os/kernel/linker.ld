ENTRY(_start)
SECTIONS {
  . = 0x10000;
  _kernel_start = .;
  .text : { *(.text.entry) *(.text*) }
  .rodata : { *(.rodata*) }
  . = ALIGN(16);
  .data : { *(.data*) }
  . = ALIGN(16);
  _image_end = .;
  /* Keep .bss out of the VGA/BIOS holes (0xA0000-0xFFFFF) and away from
     the font copy at 0x200000 and the heap at 0x800000. */
  . = 0x300000;
  _bss_start = .;
  .bss : { *(.bss*) *(COMMON) }
  . = ALIGN(16);
  _bss_end = .;
  _kernel_end = .;
}
