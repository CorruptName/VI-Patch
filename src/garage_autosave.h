#ifndef VIP_GARAGE_AUTOSAVE_H
#define VIP_GARAGE_AUTOSAVE_H
#include "garage_menu.h"
#include "garage_autosave_hook_bytes.h"
#define AM_RVA 0xE7C5800u
#define AM_SIZE 0x300u
#define AM_MAGIC 0x324D4147u
#define AM_GET 0x8F6A200u
#define AM_SET 0x8F6A210u
#define AM_GOT 0xA3EA730u
struct am_snapshot {uint64_t sequence,generation,size;uint32_t user,active;uint8_t hash[32];};
/* -1: wait for the loaded world's decision; 0: clear; 1: remember.
 * A successful save made while opted in stays opted in across a later load. */
static int am_save_choice(const struct am_snapshot *save,uint64_t current,uint64_t policy_generation,int settled,int opted){
    if(save->active)return 1;
    if(save->generation!=current)return 0;
    if(policy_generation!=current||!settled)return -1;
    return opted?1:0;
}
static int am_install_stopped(const struct gc_memory *m,uint64_t get,uint64_t set){
    uint8_t data[AM_SIZE],before[16],hook[16],original[16],code[1024];
    if(m->base!=0x400000||!gc_pointer(get)||!gc_pointer(set)||get==set)return GC_UNSUPPORTED;
    gm_u64(original,get);gm_u64(original+8,set);gm_u64(hook,m->base+AM_GET);gm_u64(hook+8,m->base+AM_SET);
    if(m->read(m->ctx,m->base+AM_GOT,before,16)||m->read(m->ctx,m->base+AM_RVA,data,sizeof data))return GC_READ_ERROR;
    int owned=gc_u32(data)==AM_MAGIC&&gc_u32(data+4)==AM_SIZE,installed=gc_equal(before,hook,16);
    if(!installed&&!gc_equal(before,original,16))return GC_UNSUPPORTED;
    if(installed&&(!owned||!gc_equal(data+8,original,16)))return GC_UNSUPPORTED;
    if(!owned)for(unsigned i=0;i<sizeof data;i++)if(data[i])return GC_UNSUPPORTED;
    for(unsigned i=0;i<sizeof am_fragments/sizeof am_fragments[0];i++){
        const struct am_fragment *f=&am_fragments[i];
        if(f->size>sizeof code||m->read(m->ctx,m->base+f->rva,code,f->size))return GC_READ_ERROR;
        if(installed){if(!gc_equal(code,f->bytes,f->size))return GC_UNSUPPORTED;}
        else for(size_t j=0;j<f->size;j++)if(code[j]&&(!owned||code[j]!=f->bytes[j]))return GC_UNSUPPORTED;
    }
    if(installed)return GC_OK;
    for(unsigned i=0;i<sizeof data;i++)data[i]=0;
    gm_u32(data,AM_MAGIC);gm_u32(data+4,AM_SIZE);gm_copy(data+8,original,16);
    for(unsigned i=0;i<sizeof am_fragments/sizeof am_fragments[0];i++){
        const struct am_fragment *f=&am_fragments[i];if(f->rva>=AM_RVA&&f->rva+f->size<=AM_RVA+AM_SIZE)gm_copy(data+f->rva-AM_RVA,f->bytes,f->size);
    }
    for(size_t off=0;off<sizeof data;off+=512){size_t n=sizeof data-off;if(n>512)n=512;if(gm_checked_write(m,m->base+AM_RVA+off,data+off,n))return GC_WRITE_ERROR;}
    for(unsigned i=0;i<sizeof am_fragments/sizeof am_fragments[0];i++){
        const struct am_fragment *f=&am_fragments[i];if(f->rva>=AM_RVA&&f->rva+f->size<=AM_RVA+AM_SIZE)continue;
        for(size_t off=0;off<f->size;off+=512){size_t n=f->size-off;if(n>512)n=512;if(gm_checked_write(m,m->base+f->rva+off,f->bytes+off,n))return GC_WRITE_ERROR;}
    }
    if(gm_checked_write(m,m->base+AM_GOT,hook,16))return gm_checked_write(m,m->base+AM_GOT,original,16)?GC_ROLLBACK_ERROR:GC_WRITE_ERROR;
    return GC_OK;
}
static int am_read(const struct gc_memory *m,int saved,struct am_snapshot *out){
    uint64_t a=m->base+AM_RVA+(saved?0x60u:0x20u),last=0;uint8_t b[64];
    if(m->read(m->ctx,a,b,64)||m->read(m->ctx,a,&last,8))return GC_READ_ERROR;
    if(last!=gc_u64(b)||(last&1))return GC_NOT_LOADED;
    if(!last)return GC_NOT_LOADED;
    if(!gc_u64(b+8)||(gc_u64(b+8)&1)||gc_u64(b+16)<=0x170||gc_u64(b+16)>0x200000||!gc_u32(b+24)||gc_u32(b+24)>=0x80000000u||gc_u32(b+28)>1)return GC_UNSUPPORTED;
    out->sequence=last;out->generation=gc_u64(b+8);out->size=gc_u64(b+16);out->user=gc_u32(b+24);out->active=gc_u32(b+28);gm_copy(out->hash,b+32,32);return GC_OK;
}
#endif
