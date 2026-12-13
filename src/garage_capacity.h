/* Experimental registration allowance, PPSA38500 01.002.001.
 * All addresses are discovered again for each request. No save data is edited.
 * See GARAGE-CAPACITY.md for evidence, scope and remaining validation.
 */
#ifndef VIP_GARAGE_CAPACITY_H
#define VIP_GARAGE_CAPACITY_H
#include <stdint.h>
#include <stddef.h>

#define GC_FUNCTION_SIZE 227u
#define GC_FUNCTION_OFFSET 0x53004u
#define GC_FUNCTION_HASH 0x3671E620u
#define GC_PROGRAM_HASH 0x0E8E47D1u
#define GC_BUILD_ID 0xEADBCE67u
#define GC_CODE_SIZE 0x44C5CFu
#define GC_POOL_RVA 0xD82F550u
#define GC_STORE_NAME_RVA 0xD82F530u

typedef int (*gc_read_fn)(void *, uint64_t, void *, size_t);
typedef int (*gc_write_fn)(void *, uint64_t, const void *, size_t);
struct gc_memory { void *ctx; gc_read_fn read; gc_write_fn write; uint64_t base; };
struct gc_target { uint64_t program, code; int on; };
enum { GC_OK=0, GC_NOT_LOADED=-1, GC_UNSUPPORTED=-2, GC_READ_ERROR=-3,
       GC_WRITE_ERROR=-4, GC_ROLLBACK_ERROR=-5, GC_AMBIGUOUS=-6 };

static const uint8_t gc_original[8]={0x7A,0x08,0xFB,0x3C,0xD9,0xF1,0xB8,0x65};
/* Encoded push_i32 40; return_1. The original enter/frame stays intact. */
static const uint8_t gc_override[8]={0xF6,0xC2,0x4D,0x94,0xA7,0xB6,0x8D,0xE6};
static uint32_t gc_u32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint64_t gc_u64(const uint8_t *p){return gc_u32(p)|(uint64_t)gc_u32(p+4)<<32;}
static int gc_equal(const uint8_t *a,const uint8_t *b,size_t n){for(size_t i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static int gc_pointer(uint64_t p){return p>=0x10000&&p<0x800000000000ULL;}
static uint32_t gc_hash(const uint8_t *p,size_t n){uint32_t h=2166136261u;for(size_t i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}

static int gc_validate_code(const uint8_t *code,int *on){
    uint8_t normalized[GC_FUNCTION_SIZE];
    if(gc_equal(code+3,gc_original,8))*on=0;
    else if(gc_equal(code+3,gc_override,8))*on=1;
    else return GC_UNSUPPORTED;
    for(size_t i=0;i<sizeof normalized;i++)normalized[i]=code[i];
    for(size_t i=0;i<8;i++)normalized[3+i]=gc_original[i];
    return gc_hash(normalized,sizeof normalized)==GC_FUNCTION_HASH?GC_OK:GC_UNSUPPORTED;
}

static int gc_find(const struct gc_memory *m,struct gc_target *out){
    uint8_t store[11],pool_header[16];
    const uint8_t name[11]={'S','c','r','i','p','t','S','t','o','r','e'};
    if(m->read(m->ctx,m->base+GC_STORE_NAME_RVA,store,sizeof store)||
       m->read(m->ctx,m->base+GC_POOL_RVA,pool_header,sizeof pool_header))return GC_READ_ERROR;
    if(!gc_equal(store,name,sizeof name))return GC_UNSUPPORTED;
    uint64_t pool=gc_u64(pool_header);uint32_t stride=gc_u32(pool_header+8),capacity=gc_u32(pool_header+12);
    if(!gc_pointer(pool)||stride!=56||!capacity||capacity>2048)return GC_UNSUPPORTED;
    int found=0;
    for(uint32_t i=0;i<capacity;i++){
        uint8_t pointer[8],header[256],code[GC_FUNCTION_SIZE];
        if(m->read(m->ctx,pool+(uint64_t)i*stride,pointer,8))return GC_READ_ERROR;
        uint64_t p=gc_u64(pointer);if(!gc_pointer(p)||(p&7))continue;
        /* Empty pool slots may retain an unusable pointer. */
        if(m->read(m->ctx,p,header,sizeof header))continue;
        if(gc_u32(header+0x10)!=GC_PROGRAM_HASH)continue;
        if(found)return GC_AMBIGUOUS;
        if(gc_u32(header+0x18)!=111||gc_u32(header+0x1C)!=GC_BUILD_ID||gc_u32(header+0xF8)!=GC_CODE_SIZE)return GC_UNSUPPORTED;
        uint64_t start=gc_u64(header+0xE8);
        if(!gc_pointer(start)||!gc_pointer(start+GC_CODE_SIZE))return GC_UNSUPPORTED;
        if(m->read(m->ctx,start+GC_FUNCTION_OFFSET,code,sizeof code))return GC_READ_ERROR;
        int on=0,r=gc_validate_code(code,&on);if(r)return r;
        out->program=p;out->code=start+GC_FUNCTION_OFFSET;out->on=on;found=1;
    }
    return found?GC_OK:GC_NOT_LOADED;
}

/* Caller must hold the game stopped, after observing a stable pause menu.
 * There is one eight-byte write. Failed verification restores the preimage.
 */
static int gc_set_stopped(const struct gc_memory *m,int want,struct gc_target *out){
    if(want!=0&&want!=1)return GC_UNSUPPORTED;
    int r=gc_find(m,out);if(r||out->on==want)return r;
    uint8_t check[8];const uint8_t *before=out->on?gc_override:gc_original,*after=want?gc_override:gc_original;
    uint64_t address=out->code+3;
    if(m->read(m->ctx,address,check,8))return GC_READ_ERROR;
    if(!gc_equal(check,before,8))return GC_UNSUPPORTED;
    int wr=m->write(m->ctx,address,after,8);
    if(!wr&&!m->read(m->ctx,address,check,8)&&gc_equal(check,after,8)){out->on=want;return GC_OK;}
    int rollback=m->write(m->ctx,address,before,8);
    if(rollback||m->read(m->ctx,address,check,8)||!gc_equal(check,before,8))return GC_ROLLBACK_ERROR;
    return GC_WRITE_ERROR;
}
#endif
