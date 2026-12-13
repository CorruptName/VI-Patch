/* VI-Patch 1.9.5 custom row. The existing native builder/translation hooks
 * receive extended tables; no stock row is repurposed or game setting saved. */
#ifndef VIP_GARAGE_MENU_H
#define VIP_GARAGE_MENU_H
#include "garage_capacity.h"
#define GM_RVA 0xE810000u
#define GM_SIZE 0x2000u
#define GM_MAGIC 0x354D4747u
#define GM_VALUE (GM_RVA+0x80u)
#define GM_RECORD (GM_RVA+0x100u)
#define GM_DESCRIPTOR (GM_RVA+0x180u)
#define GM_ROWS (GM_RVA+0x200u)
#define GM_TEXT (GM_RVA+0x400u)
#define GM_TITLE (GM_RVA+0xA00u)
#define GM_HELP (GM_RVA+0xA10u)
#define GM_TITLE_BUF (GM_RVA+0xB00u)
#define GM_HELP_BUF (GM_RVA+0xC00u)
#define GM_TITLE_KEY 0x143738B1u
#define GM_HELP_KEY 0xE435A209u
static void gm_u32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static void gm_u64(uint8_t *p,uint64_t v){gm_u32(p,(uint32_t)v);gm_u32(p+4,(uint32_t)(v>>32));}
static void gm_copy(uint8_t *d,const uint8_t *s,size_t n){for(size_t i=0;i<n;i++)d[i]=s[i];}
static int gm_checked_write(const struct gc_memory *m,uint64_t a,const void *v,size_t n){
    uint8_t check[512];if(n>sizeof check)return GC_UNSUPPORTED;
    if(m->write(m->ctx,a,v,n)||m->read(m->ctx,a,check,n)||!gc_equal(check,v,n))return GC_WRITE_ERROR;
    return GC_OK;
}
/* All native data/code publication occurs while the game is stopped. */
static int gm_install_stopped(const struct gc_memory *m){
    if(m->base!=0x400000u)return GC_UNSUPPORTED;
    static const uint8_t text_old[7]={0x4C,0x8D,0x15,0x79,0xEB,0xF5,0x00};
    static const uint8_t rows_old[7]={0x48,0x8D,0x1D,0x5F,0xB9,0x85,0x05};
    uint8_t text_new[7],rows_new[7],a[7],b[7],head[16],data[GM_SIZE];
    gm_copy(text_new,text_old,7);gm_copy(rows_new,rows_old,7);
    gm_u32(text_new+3,GM_TEXT-(0x8F6B880u+7));gm_u32(rows_new+3,GM_ROWS-(0x8F6B95Au+7));
    if(m->read(m->ctx,m->base+0x8F6B880u,a,7)||m->read(m->ctx,m->base+0x8F6B95Au,b,7))return GC_READ_ERROR;
    if(gc_equal(a,text_new,7)&&gc_equal(b,rows_new,7)){
        if(m->read(m->ctx,m->base+GM_RVA,head,8)||gc_u32(head)!=GM_MAGIC||gc_u32(head+4)!=GM_SIZE)return GC_UNSUPPORTED;
        return GC_OK;
    }
    if(!gc_equal(a,text_old,7)||!gc_equal(b,rows_old,7))return GC_UNSUPPORTED;
    if(m->read(m->ctx,m->base+GM_RVA,data,sizeof data))return GC_READ_ERROR;
    for(unsigned i=0;i<sizeof data;i++)if(data[i])return GC_UNSUPPORTED;
    /* Original lookup contains 77 entries, and the row table has 23 rows. */
    if(m->read(m->ctx,m->base+0x9ECA400u,data+0x400,8+77*16)||gc_u32(data+0x400)!=77||
       m->read(m->ctx,m->base+0xE7C72C0u,data+0x200,24*8)||gc_u64(data+0x200+23*8)!=0||
       m->read(m->ctx,m->base+0x9ECA1B0u,data+0x100,80)||
       m->read(m->ctx,m->base+0xE7C7500u,data+0x180,104))return GC_UNSUPPORTED;
    /* Check the known donor before using its native binding layout. */
    if(gc_u32(data+0x110)!=0x8B8B0024u||gc_u64(data+0x180)!=m->base+0xE7C7518u||
       gc_u32(data+0x1C4)!=0x10000u)return GC_UNSUPPORTED;
    for(unsigned i=0;i<77;i++)if(gc_u32(data+0x408+i*16)==GM_TITLE_KEY||gc_u32(data+0x408+i*16)==GM_HELP_KEY)return GC_UNSUPPORTED;
    gm_u32(data,GM_MAGIC);gm_u32(data+4,GM_SIZE);
    gm_u32(data+0x108,0x4EFABB6Au);gm_u32(data+0x10C,4); /* Experimental */
    gm_u32(data+0x110,GM_TITLE_KEY);gm_u32(data+0x114,GM_HELP_KEY);
    gm_u32(data+0x124,1010); /* after the existing experimental entries */
    gm_u64(data+0x180,m->base+GM_DESCRIPTOR+0x18);
    gm_u64(data+0x190,m->base+GM_VALUE);
    gm_u64(data+0x1A0,m->base+GM_DESCRIPTOR+0x28);
    gm_u64(data+0x1A8,m->base+GM_DESCRIPTOR+0x58);
    gm_u32(data+0x1C0,0x6A9D1E45u); /* private binding key */
    gm_u64(data+0x1E0,m->base+GM_RECORD);
    gm_u64(data+0x200+23*8,m->base+GM_DESCRIPTOR);gm_u64(data+0x200+24*8,0);
    gm_u32(data+0x400,79);
    gm_u32(data+0x408+77*16,GM_TITLE_KEY);gm_u64(data+0x410+77*16,m->base+GM_TITLE);
    gm_u32(data+0x408+78*16,GM_HELP_KEY);gm_u64(data+0x410+78*16,m->base+GM_HELP);
    uint8_t string[16];uint64_t first=gc_u64(data+0x410);
    if(!gc_pointer(first)||m->read(m->ctx,first,string,16))return GC_READ_ERROR;
    gm_u64(data+0xA00,gc_u64(string));gm_u64(data+0xA08,m->base+GM_TITLE_BUF);
    gm_u64(data+0xA10,gc_u64(string));gm_u64(data+0xA18,m->base+GM_HELP_BUF);
    const char title[]="Expanded vehicle registration: checking save...";
    const char help[]="EXPERIMENTAL: This feature may permanently change your save. Please back up your save data BEFORE enabling it. There is no supported undo option.";
    gm_copy(data+0xB00,(const uint8_t *)title,sizeof title);gm_copy(data+0xC00,(const uint8_t *)help,sizeof help);
    /* Publish data before the two RIP-relative table operands. */
    for(unsigned off=0;off<sizeof data;off+=512)if(gm_checked_write(m,m->base+GM_RVA+off,data+off,512))return GC_WRITE_ERROR;
    if(gm_checked_write(m,m->base+0x8F6B880u,text_new,7)||gm_checked_write(m,m->base+0x8F6B95Au,rows_new,7)){
        int r1=gm_checked_write(m,m->base+0x8F6B880u,text_old,7),r2=gm_checked_write(m,m->base+0x8F6B95Au,rows_old,7);
        return r1||r2?GC_ROLLBACK_ERROR:GC_WRITE_ERROR;
    }
    return GC_OK;
}
#endif
