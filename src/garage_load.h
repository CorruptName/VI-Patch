#ifndef VIP_GARAGE_LOAD_H
#define VIP_GARAGE_LOAD_H
#include "garage_menu.h"
#include "garage_load_hook_bytes.h"
#define GL_RVA 0xE7C5700u
#define GL_SIZE 0x80u
#define GL_MAGIC 0x324C4747u
#define GL_CODE 0x8F6B3C0u
#define GL_EVENT (GL_RVA+0x40u)
#define GL_ACTIVE (GL_EVENT+0x1Cu)
#define GL_SITE 0x6573F20u
struct gl_event {uint64_t sequence,cookie;uint32_t user;unsigned slot;int active;};
static int gl_slot(const uint8_t *s){
    if(s[0]!='S'||s[1]!='A'||s[2]!='R'||s[3]!='C')return -1;
    unsigned n=0;for(unsigned i=4;i<8;i++){if(s[i]<'0'||s[i]>'9')return -1;n=n*10+s[i]-'0';}
    return n<16?(int)n:-1;
}
static int gl_install_stopped(const struct gc_memory *m){
    static const uint8_t original[7]={0x80,0x3D,0x35,0x15,0xAD,0x05,0};
    uint8_t function[512],hook[7]={0xE9,0,0,0,0,0x90,0x90},data[GL_SIZE],code[sizeof gl_hook_code];
    if(m->base!=0x400000u)return GC_UNSUPPORTED;
    gm_u32(hook+1,GL_CODE-(GL_SITE+5));
    if(m->read(m->ctx,m->base+GL_SITE,function,sizeof function)||m->read(m->ctx,m->base+GL_RVA,data,sizeof data)||m->read(m->ctx,m->base+GL_CODE,code,sizeof code))return GC_READ_ERROR;
    int installed=gc_equal(function,hook,7),owned=gc_u32(data)==GL_MAGIC&&gc_u32(data+4)==GL_SIZE;
    if(!installed&&!gc_equal(function,original,7))return GC_UNSUPPORTED;
    gm_copy(function,original,7);
    if(gc_hash(function,sizeof function)!=0x6EA588A1u)return GC_UNSUPPORTED;
    if(installed)return owned&&gc_equal(code,gl_hook_code,sizeof code)?GC_OK:GC_UNSUPPORTED;
    if(!owned)for(unsigned i=0;i<sizeof data;i++)if(data[i])return GC_UNSUPPORTED;
    for(unsigned i=0;i<sizeof code;i++)if(code[i]&&(!owned||code[i]!=gl_hook_code[i]))return GC_UNSUPPORTED;
    for(unsigned i=0;i<sizeof data;i++)data[i]=0;
    gm_u32(data,GL_MAGIC);gm_u32(data+4,GL_SIZE);
    if(gm_checked_write(m,m->base+GL_RVA,data,sizeof data)||gm_checked_write(m,m->base+GL_CODE,gl_hook_code,sizeof code))return GC_WRITE_ERROR;
    if(gm_checked_write(m,m->base+GL_SITE,hook,sizeof hook))return gm_checked_write(m,m->base+GL_SITE,original,sizeof original)?GC_ROLLBACK_ERROR:GC_WRITE_ERROR;
    return GC_OK;
}
static int gl_read(const struct gc_memory *m,struct gl_event *out){
    uint8_t b[32];uint64_t last=0;
    if(m->read(m->ctx,m->base+GL_EVENT,b,sizeof b)||m->read(m->ctx,m->base+GL_EVENT,&last,8))return GC_READ_ERROR;
    uint64_t first=gc_u64(b);
    if(first!=last||(first&1))return GC_NOT_LOADED;
    if(!first){out->sequence=out->cookie=0;out->user=0;out->slot=16;out->active=gc_u32(b+28)==1;return GC_OK;}
    int slot=gl_slot(b+16);uint32_t user=gc_u32(b+24);
    if(slot<0||!user||user>=0x80000000u||gc_u32(b+28)>1)return GC_UNSUPPORTED;
    out->sequence=first;out->cookie=gc_u64(b+8);out->user=user;out->slot=(unsigned)slot;out->active=gc_u32(b+28);return GC_OK;
}
/* Install the load observer before a file name has been selected at startup.
 * An empty/stale name must not prevent reading the native activity flags. */
static int gl_activity(const struct gc_memory *m,uint32_t *kind,uint8_t *pending){
    uint32_t first=0,last=0;uint8_t p=0;
    if(m->read(m->ctx,m->base+0xC359740u,&first,4)||
       m->read(m->ctx,m->base+0xC342D72u,&p,1)||
       m->read(m->ctx,m->base+0xC359740u,&last,4))return GC_READ_ERROR;
    if(first!=last||first>32||p>1)return GC_NOT_LOADED;
    *kind=first;*pending=p;return GC_OK;
}
/* Native operation 3 was observed loading a chosen save; 5 writes a manual
 * slot, 6 writes the autosave. The file name alone is NOT a loaded-save ID. */
static int gl_operation(const struct gc_memory *m,uint32_t *kind,uint8_t *pending,uint32_t *user,unsigned *slot){
    uint32_t k1=0,k2=0,index=0,id=0;uint8_t name[16],p=0;
    if(m->read(m->ctx,m->base+0xC359740u,&k1,4)||m->read(m->ctx,m->base+0xC342D72u,&p,1)||
       m->read(m->ctx,m->base+0xC045230u,name,16)||m->read(m->ctx,m->base+0xC05D820u,&index,4)||index>3||
       m->read(m->ctx,m->base+0xE061908u+index*8,&id,4)||
       m->read(m->ctx,m->base+0xC359740u,&k2,4))return GC_READ_ERROR;
    int s=gl_slot(name);
    if(k1!=k2||k1>32||p>1||s<0||name[8]||!id||id>=0x80000000u)return GC_NOT_LOADED;
    *kind=k1;*pending=p;*user=id;*slot=(unsigned)s;return GC_OK;
}
#endif
