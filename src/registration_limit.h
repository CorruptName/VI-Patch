/* Test4: limit the registration eligibility check, leaving physical capacity
 * unchanged. All other eligibility conditions remain in the original code. */
#ifndef VIP_REGISTRATION_LIMIT_H
#define VIP_REGISTRATION_LIMIT_H
#include "phone_assignment.h"
#define GR_PROGRAM_HASH 0x08D17348u
#define GR_CODE_SIZE 0x9D2547u
#define GR_FUNCTION_OFFSET 0x272BE3u
#define GR_FUNCTION_SIZE 845u
#define GR_FUNCTION_HASH 0xA7A0B94Bu
struct gr_target { uint64_t program, code; int on; };
static const uint32_t gr_offsets[2]={0x272EA4u,0x272EDBu};
/* load_i32_p0_o8(0x28) -> push_u8(40): comparison and limit error text. */
static const uint8_t gr_before[3]={0x89,0x82,0x4D},gr_after[3]={0xB9,0x3E,0x4D};
static int gr_validate(const struct gc_memory *m,uint64_t code,int *on){
    uint8_t b[GR_FUNCTION_SIZE];unsigned mask=0;
    if(m->read(m->ctx,code+GR_FUNCTION_OFFSET,b,sizeof b))return GC_READ_ERROR;
    for(unsigned i=0;i<2;i++){
        uint8_t *p=b+gr_offsets[i]-GR_FUNCTION_OFFSET;
        if(gc_equal(p,gr_after,3))mask|=1u<<i;
        else if(!gc_equal(p,gr_before,3))return GC_UNSUPPORTED;
        for(unsigned j=0;j<3;j++)p[j]=gr_before[j];
    }
    if((mask!=0&&mask!=3)||gc_hash(b,sizeof b)!=GR_FUNCTION_HASH)return GC_UNSUPPORTED;
    *on=mask==3;return GC_OK;
}
static int gr_find(const struct gc_memory *m,struct gr_target *out){
    uint8_t name[11],h[16];
    const uint8_t expected[11]={'S','c','r','i','p','t','S','t','o','r','e'};
    if(m->read(m->ctx,m->base+GC_STORE_NAME_RVA,name,11)||m->read(m->ctx,m->base+GC_POOL_RVA,h,16))return GC_READ_ERROR;
    if(!gc_equal(name,expected,11))return GC_UNSUPPORTED;
    uint64_t pool=gc_u64(h);uint32_t stride=gc_u32(h+8),count=gc_u32(h+12);
    if(!gc_pointer(pool)||stride!=56||!count||count>2048)return GC_UNSUPPORTED;
    int found=0;
    for(uint32_t i=0;i<count;i++){
        uint8_t ptr[8],head[256];
        if(m->read(m->ctx,pool+(uint64_t)i*stride,ptr,8))return GC_READ_ERROR;
        uint64_t p=gc_u64(ptr);if(!gc_pointer(p)||(p&7))continue;
        if(m->read(m->ctx,p,head,sizeof head))continue;
        if(gc_u32(head+0x10)!=GR_PROGRAM_HASH)continue;
        if(found)return GC_AMBIGUOUS;
        if(gc_u32(head+0x18)!=111||gc_u32(head+0x1C)!=GC_BUILD_ID||gc_u32(head+0xF8)!=GR_CODE_SIZE)return GC_UNSUPPORTED;
        uint64_t code=gc_u64(head+0xE8);
        if(!gc_pointer(code)||!gc_pointer(code+GR_CODE_SIZE))return GC_UNSUPPORTED;
        int on=0,r=gr_validate(m,code,&on);if(r)return r;
        out->program=p;out->code=code;out->on=on;found=1;
    }
    return found?GC_OK:GC_NOT_LOADED;
}
/* The game must be stopped. Roll back both sites on write/readback failure. */
static int gr_set_stopped(const struct gc_memory *m,int want,struct gr_target *out){
    if(want!=0&&want!=1)return GC_UNSUPPORTED;
    int r=gr_find(m,out);if(r||out->on==want)return r;
    const uint8_t *before=out->on?gr_after:gr_before,*after=want?gr_after:gr_before;
    for(unsigned i=0;i<2;i++){
        uint8_t check[3];
        if(m->read(m->ctx,out->code+gr_offsets[i],check,3)||!gc_equal(check,before,3))return GC_READ_ERROR;
    }
    int failed=0;
    for(unsigned i=0;i<2;i++){
        uint8_t check[3];uint64_t a=out->code+gr_offsets[i];
        if(m->write(m->ctx,a,after,3)||m->read(m->ctx,a,check,3)||!gc_equal(check,after,3)){failed=1;break;}
    }
    if(!failed){out->on=want;return GC_OK;}
    int rollback=0;
    for(unsigned i=0;i<2;i++){
        uint8_t check[3];uint64_t a=out->code+gr_offsets[i];
        if(m->write(m->ctx,a,before,3)||m->read(m->ctx,a,check,3)||!gc_equal(check,before,3))rollback=1;
    }
    return rollback?GC_ROLLBACK_ERROR:GC_WRITE_ERROR;
}
/* Preflight all targets. Remove a recognized legacy capacity override, then
 * apply registration/phone changes. On failure restore each prior state. */
static int registration_bundle_set_stopped(const struct gc_memory *m,int want,
    struct gc_target *capacity,struct gr_target *registration,struct gp_target *phone){
    if(want!=0&&want!=1)return GC_UNSUPPORTED;
    int r=gc_find(m,capacity);if(r)return r;
    r=gr_find(m,registration);if(r)return r;
    r=gp_find(m,phone);if(r)return r;
    int old_capacity=capacity->on,old_registration=registration->on;
    r=gc_set_stopped(m,0,capacity);if(r)return r;
    r=gr_set_stopped(m,want,registration);
    if(r){if(gc_set_stopped(m,old_capacity,capacity))return GC_ROLLBACK_ERROR;return r;}
    r=gp_set_stopped(m,want,phone);
    if(r){
        int undo_registration=gr_set_stopped(m,old_registration,registration);
        int undo_capacity=gc_set_stopped(m,old_capacity,capacity);
        if(undo_registration||undo_capacity)return GC_ROLLBACK_ERROR;
    }
    return r;
}
#endif
