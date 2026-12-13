SECTIONS {
 .get 0x8F6A200 : { *(.entry_get) }
 .set 0x8F6A210 : { *(.entry_set) }
 .observe 0x8F6B440 : { *(.text.am_observe) }
 .update 0x8F6AD20 : { *(.text.gh_update) }
 .final 0x8F6A940 : { *(.text.gh_final) }
 .block 0x8F6B9A0 : { *(.text.gh_block) }
 .constants 0xE7C5900 : { *(.rodata*) }
 /DISCARD/ : { *(.eh_frame*) *(.comment*) }
 ASSERT(SIZEOF(.get)<=0x10,"Get entry exceeds reservation")
 ASSERT(SIZEOF(.set)<=0x10,"Set entry exceeds reservation")
 ASSERT(SIZEOF(.observe)<=0x2C0,"Observer exceeds reservation")
 ASSERT(SIZEOF(.update)<=0xE0,"SHA update exceeds reservation")
 ASSERT(SIZEOF(.final)<=0x220,"SHA final exceeds reservation")
 ASSERT(SIZEOF(.block)<=0x260,"SHA block exceeds reservation")
 ASSERT(SIZEOF(.constants)<=0x120,"SHA constants exceed reservation")
}
am_data = 0xE7C5800;
am_generation = 0xE7C5740;
am_active = 0xE7C575C;
am_operation = 0xC359740;
am_filename = 0xC045230;
