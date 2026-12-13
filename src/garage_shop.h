/* Shop-only capacity consumers. Keep the physical capacity getter original. */
#ifndef VIP_GARAGE_SHOP_H
#define VIP_GARAGE_SHOP_H
#include "registration_limit.h"
struct gs_target { uint64_t program, code; int on; };
static const uint32_t gs_functions[2]={0x600C66u,0x8455BBu};
static const uint32_t gs_sizes[2]={560u,2946u};
static const uint32_t gs_hashes[2]={0xEB40F94Bu,0xDCBAEF2Du};
static const uint32_t gs_offsets[2]={0x600CC7u,0x8455C1u};
/* load manager; call capacity -> push_u8 40; three existing VM no-ops. */
static const uint8_t gs_before[9]={0x03,0x8B,0x75,0x68,0x40,0xE0,0x22,0xD6,0xDC};
static const uint8_t gs_after[9]={0xB9,0x3E,0x4D,0,0,0,0,0,0};
static int gs_find(const struct gc_memory *m,struct gs_target *out){
    struct gr_target r={0};int e=gr_find(m,&r);if(e)return e;
    uint8_t b[2946];unsigned mask=0;
    for(unsigned i=0;i<2;i++){
        if(m->read(m->ctx,r.code+gs_functions[i],b,gs_sizes[i]))return GC_READ_ERROR;
        uint8_t *p=b+gs_offsets[i]-gs_functions[i];
        if(gc_equal(p,gs_after,9))mask|=1u<<i;
        else if(!gc_equal(p,gs_before,9))return GC_UNSUPPORTED;
        for(unsigned j=0;j<9;j++)p[j]=gs_before[j];
        if(gc_hash(b,gs_sizes[i])!=gs_hashes[i])return GC_UNSUPPORTED;
    }
    if(mask!=0&&mask!=3)return GC_UNSUPPORTED;
    out->program=r.program;out->code=r.code;out->on=mask==3;return GC_OK;
}
static int gs_set_stopped(const struct gc_memory *m,int want,struct gs_target *out){
    if(want!=0&&want!=1)return GC_UNSUPPORTED;
    int e=gs_find(m,out);if(e||out->on==want)return e;
    const uint8_t *old=out->on?gs_after:gs_before,*next=want?gs_after:gs_before;
    for(unsigned i=0;i<2;i++){
        uint8_t b[9];
        if(m->read(m->ctx,out->code+gs_offsets[i],b,9)||!gc_equal(b,old,9))return GC_READ_ERROR;
    }
    int failed=0;
    for(unsigned i=0;i<2;i++){
        uint8_t b[9];uint64_t a=out->code+gs_offsets[i];
        if(m->write(m->ctx,a,next,9)||m->read(m->ctx,a,b,9)||!gc_equal(b,next,9)){failed=1;break;}
    }
    if(!failed){out->on=want;return GC_OK;}
    int rollback=0;
    for(unsigned i=0;i<2;i++){
        uint8_t b[9];uint64_t a=out->code+gs_offsets[i];
        int w=m->write(m->ctx,a,old,9),r=m->read(m->ctx,a,b,9);
        if(w||r||!gc_equal(b,old,9))rollback=1;
    }
    return rollback?GC_ROLLBACK_ERROR:GC_WRITE_ERROR;
}
static int garage_full_set_stopped(const struct gc_memory *m,int want,
        struct gc_target *capacity,struct gr_target *registration,
        struct gp_target *phone,struct gs_target *shop){
    if(want!=0&&want!=1)return GC_UNSUPPORTED;
    int e=gc_find(m,capacity);if(e)return e;
    if((e=gr_find(m,registration))||(e=gp_find(m,phone))||(e=gs_find(m,shop)))return e;
    int old=shop->on;
    if((e=gs_set_stopped(m,want,shop)))return e;
    e=registration_bundle_set_stopped(m,want,capacity,registration,phone);
    if(e){int undo=gs_set_stopped(m,old,shop);if(undo)return GC_ROLLBACK_ERROR;}
    return e;
}
#endif
