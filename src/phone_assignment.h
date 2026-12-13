/* Phone-only assignment checks for PPSA38500 01.002.001.
 * Select the saved assignment flag (vehicle view byte 9), not equipped (8).
 * This changes phone sorting/badges; it does not repair storage or save data.
 */
#ifndef VIP_PHONE_ASSIGNMENT_H
#define VIP_PHONE_ASSIGNMENT_H
#include "garage_capacity.h"
#define GP_PROGRAM_HASH 0x17CA1D94u
#define GP_CODE_SIZE 0x2EDE2Du
struct gp_target { uint64_t program, code; int on; };
static const uint32_t gp_offsets[3]={0x1A34BCu,0x1A373Cu,0x28A92Eu};
static const uint8_t gp_before[3]={0xBC,0xBC,0xAD},gp_after[3]={0x19,0x19,0x08};
static int gp_validate(const struct gc_memory *m,uint64_t code,int *on){
    const uint32_t starts[2]={0x1A341D,0x28A5F8},sizes[2]={848,1307},hashes[2]={0x101217BD,0x2D78DE1B};
    uint8_t bytes[1307];unsigned mask=0;
    for(unsigned f=0;f<2;f++){
        if(m->read(m->ctx,code+starts[f],bytes,sizes[f]))return GC_READ_ERROR;
        for(unsigned p=0;p<3;p++)if(gp_offsets[p]>=starts[f]&&gp_offsets[p]<starts[f]+sizes[f]){
            uint32_t i=gp_offsets[p]-starts[f];
            if(bytes[i]==gp_after[p])mask|=1u<<p;
            else if(bytes[i]!=gp_before[p])return GC_UNSUPPORTED;
            bytes[i]=gp_before[p];
        }
        if(gc_hash(bytes,sizes[f])!=hashes[f])return GC_UNSUPPORTED;
    }
    if(mask!=0&&mask!=7)return GC_UNSUPPORTED;
    *on=mask==7;return GC_OK;
}
static int gp_find(const struct gc_memory *m,struct gp_target *out){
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
        if(gc_u32(head+0x10)!=GP_PROGRAM_HASH)continue;
        if(found)return GC_AMBIGUOUS;
        if(gc_u32(head+0x18)!=111||gc_u32(head+0x1C)!=GC_BUILD_ID||gc_u32(head+0xF8)!=GP_CODE_SIZE)return GC_UNSUPPORTED;
        uint64_t code=gc_u64(head+0xE8);
        if(!gc_pointer(code)||!gc_pointer(code+GP_CODE_SIZE))return GC_UNSUPPORTED;
        int on=0,r=gp_validate(m,code,&on);if(r)return r;
        out->program=p;out->code=code;out->on=on;found=1;
    }
    return found?GC_OK:GC_NOT_LOADED;
}
/* Game must be stopped. Restore every byte to its preimage on any failure. */
static int gp_set_stopped(const struct gc_memory *m,int want,struct gp_target *out){
    if(want!=0&&want!=1)return GC_UNSUPPORTED;
    int r=gp_find(m,out);if(r||out->on==want)return r;
    const uint8_t *before=out->on?gp_after:gp_before,*after=want?gp_after:gp_before;
    for(unsigned i=0;i<3;i++){
        uint8_t check=0;
        if(m->read(m->ctx,out->code+gp_offsets[i],&check,1)||check!=before[i])return GC_READ_ERROR;
    }
    int failed=0;
    for(unsigned i=0;i<3;i++){
        uint8_t check=0;uint64_t a=out->code+gp_offsets[i];
        if(m->write(m->ctx,a,after+i,1)||m->read(m->ctx,a,&check,1)||check!=after[i]){failed=1;break;}
    }
    if(!failed){out->on=want;return GC_OK;}
    int rollback=0;
    for(unsigned i=0;i<3;i++){
        uint8_t check=0;uint64_t a=out->code+gp_offsets[i];
        if(m->write(m->ctx,a,before+i,1)||m->read(m->ctx,a,&check,1)||check!=before[i])rollback=1;
    }
    return rollback?GC_ROLLBACK_ERROR:GC_WRITE_ERROR;
}
static inline int garage_bundle_set_stopped(const struct gc_memory *m,int want,struct gc_target *capacity,struct gp_target *phone){
    if(want!=0&&want!=1)return GC_UNSUPPORTED;
    int r=gc_find(m,capacity);if(r)return r;
    r=gp_find(m,phone);if(r)return r;
    int old_capacity=capacity->on;
    r=gc_set_stopped(m,want,capacity);if(r)return r;
    r=gp_set_stopped(m,want,phone);
    if(r){int undo=gc_set_stopped(m,old_capacity,capacity);if(undo)return GC_ROLLBACK_ERROR;}
    return r;
}
#endif
