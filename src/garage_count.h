/* Read-only count for the supported story inventory layout. No native calls,
 * writes or cached item pointers. Unknown vehicle containers fail closed. */
#ifndef VIP_GARAGE_COUNT_H
#define VIP_GARAGE_COUNT_H
#include "garage_capacity.h"
struct gn_snapshot {
    uint64_t manager, context, inventory, table, groups;
    uint32_t handle, owner, count, flags, fingerprint;
};
/* Mirrors the count filters in story 0530E7. The F5D60055 container is
 * character inventory f_38, explicitly excluded by that function. */
static int gn_include(uint32_t id,uint32_t flags,uint32_t parent,uint32_t unlocked){
    if(!id||(flags&0x12000u)||parent==0xF5D60055u)return 0;
    if(parent!=0x48C26615u&&parent!=0x55A21112u&&parent!=0x6B5ED08Cu)return -1;
    if(id==0xFBC312FDu&&!(unlocked&8))return 0;
    if(id==0xFDC63D86u&&!(unlocked&32))return 0;
    if(id==0x58AA0CBEu&&!(unlocked&2))return 0;
    return 1;
}
static int gn_read(const struct gc_memory *m,uint64_t manager,uint64_t manager_type,struct gn_snapshot *out){
    uint8_t mh[0x140],ch[16],h[16],group[0x190],entry[0x88];
    if(m->read(m->ctx,manager,mh,sizeof mh))return GC_READ_ERROR;
    if((gc_u64(mh)&0x00FFFFFFFFFFFFFFULL)!=manager_type)return GC_NOT_LOADED;
    uint32_t owner=gc_u32(mh+0x124),unlocked=gc_u32(mh+0x138);
    if(owner!=0x072B3FF4u&&owner!=0xD058819Fu)return GC_NOT_LOADED;
    uint64_t context=gc_u64(mh+0xA8);
    if(!gc_pointer(context)||m->read(m->ctx,context,ch,sizeof ch))return GC_READ_ERROR;
    uint32_t handle=gc_u32(ch+8);
    if(handle!=0xC0000002u&&handle!=0xC0000003u)return GC_NOT_LOADED;
    if(m->read(m->ctx,m->base+0xDCDBCA8u,h,8))return GC_READ_ERROR;
    uint64_t native=gc_u64(h);
    if(!gc_pointer(native)||m->read(m->ctx,native+0x77C8,h,16))return GC_READ_ERROR;
    uint32_t n=gc_u32(h);uint64_t groups=gc_u64(h+8),inventory=0;
    if(!n||n>256||!gc_pointer(groups))return GC_NOT_LOADED;
    for(uint32_t i=0;i<n;i++){
        if(m->read(m->ctx,groups+(uint64_t)i*0x110,group,0x110))return GC_READ_ERROR;
        for(unsigned j=0;j<16;j++)if(group[j]<128&&gc_u32(group+0x10+j*16)==handle){
            if(inventory)return GC_AMBIGUOUS;
            inventory=gc_u64(group+0x18+j*16);
        }
    }
    if(!gc_pointer(inventory)||m->read(m->ctx,inventory+0x10,h,8))return GC_NOT_LOADED;
    uint64_t table=gc_u64(h);
    if(!gc_pointer(table)||m->read(m->ctx,table+0x60,h,16))return GC_READ_ERROR;
    n=gc_u32(h);groups=gc_u64(h+8);
    if(!n||n>4096||!gc_pointer(groups))return GC_NOT_LOADED;
    uint32_t count=0,seen_count=0,seen[256],fingerprint=0;
    for(uint32_t i=0;i<n;i++){
        if(m->read(m->ctx,groups+(uint64_t)i*0x190,group,sizeof group))return GC_READ_ERROR;
        for(unsigned j=0;j<16;j++)if(group[j]<128){
            uint64_t node=gc_u64(group+0x20+j*24),vt,fn;
            if(!gc_pointer(node)||m->read(m->ctx,node,h,8))return GC_READ_ERROR;
            vt=gc_u64(h);
            if(!gc_pointer(vt)||m->read(m->ctx,vt+0x40,h,8))return GC_READ_ERROR;
            fn=gc_u64(h);
            if(fn!=m->base+0x1D4C740u)continue;
            const uint8_t getter[5]={0x48,0x8D,0x47,0x48,0xC3};
            if(m->read(m->ctx,fn,h,5)||!gc_equal(h,getter,5))return GC_UNSUPPORTED;
            if(m->read(m->ctx,node,entry,sizeof entry))return GC_READ_ERROR;
            uint64_t type=gc_u64(entry+0x48);
            if(!gc_pointer(type)||m->read(m->ctx,type-0x14,h,4))return GC_READ_ERROR;
            if(gc_u32(h)!=0xDD245B9Cu)continue;
            uint64_t parent=gc_u64(entry+0x30);
            if(!gc_pointer(parent)||m->read(m->ctx,parent+0x40,h,4))return GC_READ_ERROR;
            uint32_t id=gc_u32(entry+0x5C),flags=gc_u32(entry+0x6C),slot=gc_u32(h);
            int include=gn_include(id,flags,slot,unlocked);
            if(include<0)return GC_UNSUPPORTED;
            if(!include)continue;
            if(seen_count==256)return GC_UNSUPPORTED;
            for(unsigned k=0;k<seen_count;k++)if(seen[k]==id)return GC_AMBIGUOUS;
            seen[seen_count++]=id;count++;
            fingerprint^=id*0x9E3779B9u;
        }
    }
    /* Recheck container identity and manager state after traversal. */
    uint8_t tail[16],end[0x140];
    if(m->read(m->ctx,table+0x60,tail,16)||gc_u32(tail)!=n||gc_u64(tail+8)!=groups||
       m->read(m->ctx,manager,end,sizeof end)||!gc_equal(mh,end,sizeof end))return GC_READ_ERROR;
    if(m->read(m->ctx,context,ch,sizeof ch)||gc_u32(ch+8)!=handle)return GC_READ_ERROR;
    out->manager=manager;out->context=context;out->inventory=inventory;out->table=table;out->groups=groups;
    out->handle=handle;out->owner=owner;out->count=count;out->flags=unlocked;out->fingerprint=fingerprint;
    return GC_OK;
}
#endif
