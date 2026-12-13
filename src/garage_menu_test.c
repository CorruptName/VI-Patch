#include "garage_menu.h"
#include "garage_count.h"
static uint8_t owned[GM_SIZE],lookup[8+77*16],rows[24*8],record[80],descriptor[104],string_object[16];
static uint8_t text_hook[7],rows_hook[7];
static uint8_t enable_original[184],enable_function[184],root_pointer[8],root[0x228],groups[32],row_pointers[16],live_rows[2][0x70];
uint8_t *menu_fixture(void){return enable_original;}
uint8_t *menu_stub(void){static uint8_t stub[GM_LOCK_SIZE],hook[6];gm_lock_bytes(0x400000,stub,hook);return stub;}
static int writes,fail_at,fail_reads;
static const uint64_t BASE=0x400000;
void *memcpy(void *d,const void *s,size_t n){gm_copy(d,s,n);return d;}
void *memset(void *d,int c,size_t n){uint8_t *p=d;for(size_t i=0;i<n;i++)p[i]=(uint8_t)c;return d;}
static uint8_t *mapped(uint64_t a,size_t n){
    a-=BASE;
    if(a>=GM_RVA&&a+n<=GM_RVA+GM_SIZE)return owned+(size_t)(a-GM_RVA);
    if(a==GM_ENABLE_SITE&&n<=sizeof enable_function)return enable_function;
    if(a==0xE7C7218&&n==8)return root_pointer;
    if(a>=0x10000000&&a+n<=0x10000000+sizeof root)return root+(size_t)(a-0x10000000);
    if(a==0x10001000&&n==32)return groups;
    if(a>=0x10002000&&a+n<=0x10002010)return row_pointers+(size_t)(a-0x10002000);
    for(unsigned i=0;i<2;i++)if(a>=0x10003000+i*0x100&&a+n<=0x10003000+i*0x100+0x70)return live_rows[i]+(size_t)(a-(0x10003000+i*0x100));
    if(a==0x8F6B880&&n==7)return text_hook;
    if(a==0x8F6B95A&&n==7)return rows_hook;
    if(a==0x9ECA400&&n==sizeof lookup)return lookup;
    if(a==0xE7C72C0&&n==sizeof rows)return rows;
    if(a==0x9ECA1B0&&n==80)return record;
    if(a==0xE7C7500&&n==104)return descriptor;
    if(a==0x9ECA8D8&&n==16)return string_object;
    return 0;
}
static int rd(void *ctx,uint64_t a,void *v,size_t n){(void)ctx;uint8_t *p=mapped(a,n);if(!p||fail_reads)return -1;gm_copy(v,p,n);return 0;}
static int wr(void *ctx,uint64_t a,const void *v,size_t n){(void)ctx;uint8_t *p=mapped(a,n);if(!p)return -1;writes++;if(writes==fail_at){gm_copy(p,v,n/2);return -1;}gm_copy(p,v,n);return 0;}
static void reset(void){
    memset(owned,0,sizeof owned);memset(lookup,0,sizeof lookup);memset(rows,0,sizeof rows);
    memset(record,0,sizeof record);memset(descriptor,0,sizeof descriptor);memset(string_object,0,sizeof string_object);
    const uint8_t t[7]={0x4C,0x8D,0x15,0x79,0xEB,0xF5,0},r[7]={0x48,0x8D,0x1D,0x5F,0xB9,0x85,5};
    gm_copy(text_hook,t,7);gm_copy(rows_hook,r,7);
    gm_u32(lookup,77);gm_u64(lookup+16,BASE+0x9ECA8D8u);
    for(unsigned i=0;i<23;i++)gm_u64(rows+i*8,BASE+0xE7C7500u+i*104);
    gm_u32(record+16,0x8B8B0024u);gm_u64(descriptor,BASE+0xE7C7518u);gm_u32(descriptor+0x44,0x10000);
    gm_u64(string_object,BASE+0x8F6B8CCu);writes=fail_at=fail_reads=0;
    gm_copy(enable_function,enable_original,sizeof enable_function);
    memset(root,0,sizeof root);memset(groups,0,sizeof groups);memset(live_rows,0,sizeof live_rows);
    gm_u64(root_pointer,BASE+0x10000000);gm_u32(root+0x21C,1);gm_u64(root+0x220,BASE+0x10001000);
    gm_u32(groups+4,2);gm_u64(groups+8,BASE+0x10002000);
    for(unsigned i=0;i<2;i++){
        gm_u64(row_pointers+i*8,BASE+0x10003000+i*0x100);
        gm_u64(live_rows[i],BASE+0xA0E0F00);gm_u32(live_rows[i]+0x1C,GM_TITLE_KEY);
        gm_u64(live_rows[i]+0x50,BASE+GM_VALUE+i*4);
        live_rows[i][0x39]=1;live_rows[i][0x3A]=0;live_rows[i][0x68]=0;
    }
}
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
int run_menu_test(int id){
    reset();struct gc_memory m={0,rd,wr,BASE};(void)gn_read;(void)gc_set_stopped;
    switch(id){
    case 0:CHECK(gm_install_stopped(&m)==GC_OK);CHECK(gc_u32(owned)==GM_MAGIC&&gc_u32(owned+0x400)==79);CHECK(gc_equal(owned+0x408,lookup+8,77*16));CHECK(gc_u64(owned+0x2B8)==BASE+GM_DESCRIPTOR&&gc_u64(owned+0x2C0)==0);CHECK(gc_u32(owned+0x110)==GM_TITLE_KEY&&gc_u32(owned+0x114)==GM_HELP_KEY);break;
    case 1:CHECK(gm_install_stopped(&m)==GC_OK);writes=0;CHECK(gm_install_stopped(&m)==GC_OK&&!writes);break;
    case 2:text_hook[0]^=1;CHECK(gm_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
    case 3:rows_hook[6]^=1;CHECK(gm_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
    case 4:owned[99]=1;CHECK(gm_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
    case 5:lookup[0]=78;CHECK(gm_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
    case 6:record[16]^=1;CHECK(gm_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
    case 7:fail_reads=1;CHECK(gm_install_stopped(&m)==GC_READ_ERROR&&!writes);break;
    case 8:m.base=0x500000;CHECK(gm_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
    case 9:fail_at=1;CHECK(gm_install_stopped(&m)==GC_WRITE_ERROR);CHECK(gc_u32(text_hook+3)==0xF5EB79u&&gc_u32(rows_hook+3)==0x585B95Fu);break;
    case 10:case 11:fail_at=id==10?17:18;CHECK(gm_install_stopped(&m)==GC_WRITE_ERROR);CHECK(gc_u32(text_hook+3)==0xF5EB79u&&gc_u32(rows_hook+3)==0x585B95Fu);break;
    case 12:CHECK(gn_include(1,0,0x48C26615,0)==1);CHECK(gn_include(1,0,0x55A21112,0)==1);CHECK(gn_include(1,0,0x6B5ED08C,0)==1);break;
    case 13:CHECK(!gn_include(1,0,0xF5D60055,0));CHECK(!gn_include(0,0,0x48C26615,0));break;
    case 14:CHECK(!gn_include(1,8192,0x48C26615,0));CHECK(!gn_include(1,65536,0x48C26615,0));break;
    case 15:CHECK(gn_include(1,0,0x12345678,0)==-1);break;
    case 16:CHECK(!gn_include(0xFBC312FD,0,0x6B5ED08C,0));CHECK(gn_include(0xFBC312FD,0,0x6B5ED08C,8)==1);break;
    case 17:CHECK(!gn_include(0xFDC63D86,0,0x6B5ED08C,8));CHECK(gn_include(0xFDC63D86,0,0x6B5ED08C,32)==1);break;
    case 18:CHECK(!gn_include(0x58AA0CBE,0,0x6B5ED08C,8));CHECK(gn_include(0x58AA0CBE,0,0x6B5ED08C,2)==1);break;
    case 19:CHECK(!gm_lock_install_stopped(&m));writes=0;CHECK(!gm_lock_install_stopped(&m)&&!writes);break;
    case 20:enable_function[20]^=1;CHECK(gm_lock_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
    case 21:enable_function[0]^=1;CHECK(gm_lock_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
    case 22:owned[0xD00]=1;CHECK(gm_lock_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
    case 23:CHECK(!gm_lock_install_stopped(&m));owned[0xD01]^=1;writes=0;CHECK(gm_lock_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
    case 24:fail_at=1;CHECK(gm_lock_install_stopped(&m)==GC_WRITE_ERROR);CHECK(gc_equal(enable_function,enable_original,184));break;
    case 25:fail_at=2;CHECK(gm_lock_install_stopped(&m)==GC_WRITE_ERROR);CHECK(gc_equal(enable_function,enable_original,184));break;
    case 26:CHECK(!gm_row_state_stopped(&m,1,0));CHECK(gc_u32(owned+0x80)==1&&!owned[0x84]);CHECK(live_rows[0][0x38]==1&&live_rows[1][0x38]==0);CHECK(live_rows[0][0x39]==1&&!live_rows[0][0x3A]&&!live_rows[0][0x68]);break;
    case 27:CHECK(!gm_row_state_stopped(&m,1,0));CHECK(!gm_row_state_stopped(&m,0,1));CHECK(!live_rows[0][0x38]&&owned[0x84]==1&&!gc_u32(owned+0x80));break;
    case 28:live_rows[0][0x1C]^=1;CHECK(!gm_row_state_stopped(&m,1,0));CHECK(!live_rows[0][0x38]&&!live_rows[1][0x38]);break;
    case 29:live_rows[0][0]^=1;CHECK(!gm_row_state_stopped(&m,1,0));CHECK(!live_rows[0][0x38]);break;
    case 30:memset(root_pointer,0,8);CHECK(!gm_row_state_stopped(&m,1,0));CHECK(gc_u32(owned+0x80)==1&&!owned[0x84]);break;
    case 31:enable_function[0x7B]=0;CHECK(!gm_lock_install_stopped(&m));CHECK(enable_function[0x7B]==0);writes=0;CHECK(!gm_lock_install_stopped(&m)&&!writes);break;
    case 32:enable_function[0x7B]=1;CHECK(gm_lock_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
    case 33:enable_function[0x7B]=0;enable_function[0x7A]^=1;CHECK(gm_lock_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
    default:return -1;
    }return 0;
}
