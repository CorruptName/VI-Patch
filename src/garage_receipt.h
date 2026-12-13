#ifndef VIP_GARAGE_RECEIPT_H
#define VIP_GARAGE_RECEIPT_H
#include "garage_menu.h"
struct gd_image {uint64_t size;uint8_t hash[32];};
static int gd_key(uint32_t user,unsigned slot){return user&&user<0x80000000u&&slot<16;}
static int gd_equal(const struct gd_image *a,const struct gd_image *b){return a->size==b->size&&gc_equal(a->hash,b->hash,32);}
/* Fixed little-endian receipt: magic/version, user, slot, size, SHA-256.
 * Reject truncation, trailing bytes and cross-account/cross-slot copies. */
static void gd_encode(uint8_t b[56],uint32_t user,unsigned slot,const struct gd_image *im){
    gm_u32(b,0x314F4347u);gm_u32(b+4,user);gm_u32(b+8,slot);gm_u32(b+12,0);
    gm_u64(b+16,im->size);gm_copy(b+24,im->hash,32);
}
static int gd_matches(const uint8_t b[56],uint32_t user,unsigned slot,const struct gd_image *im){
    return gd_key(user,slot)&&gc_u32(b)==0x314F4347u&&gc_u32(b+4)==user&&gc_u32(b+8)==slot&&
        !gc_u32(b+12)&&gc_u64(b+16)==im->size&&gc_equal(b+24,im->hash,32);
}
#endif
