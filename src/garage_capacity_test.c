/* Freestanding tests: the runner supplies the owner's 227-byte function.
 * No extracted game code or save data is included in this repository. */
#include "garage_capacity.h"
static uint8_t fixture[GC_FUNCTION_SIZE],code[GC_FUNCTION_SIZE],store[11],pool_head[16],pool[112],header[256];
static int writes,fail_write,fail_read;
static const uint64_t POOL=0x100000,PROGRAM=0x200000,CODE=0x300000;
void *memcpy(void *dst,const void *src,size_t n){uint8_t *d=dst;const uint8_t *s=src;for(size_t i=0;i<n;i++)d[i]=s[i];return dst;}
void *memset(void *dst,int v,size_t n){uint8_t *d=dst;for(size_t i=0;i<n;i++)d[i]=(uint8_t)v;return dst;}
static void put32(uint8_t *p,uint32_t v){for(int i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static void put64(uint8_t *p,uint64_t v){put32(p,(uint32_t)v);put32(p+4,(uint32_t)(v>>32));}
static int mapped(uint64_t a,void *out,size_t n,uint64_t base,uint8_t *data,size_t size){
    if(a<base||a-base>size||n>size-(size_t)(a-base))return -1;
    memcpy(out,data+(size_t)(a-base),n);return 0;
}
static int read_mock(void *ctx,uint64_t a,void *out,size_t n){
    (void)ctx;if(fail_read)return -1;
    if(!mapped(a,out,n,GC_STORE_NAME_RVA,store,sizeof store))return 0;
    if(!mapped(a,out,n,GC_POOL_RVA,pool_head,sizeof pool_head))return 0;
    if(!mapped(a,out,n,POOL,pool,sizeof pool))return 0;
    if(!mapped(a,out,n,PROGRAM,header,sizeof header))return 0;
    return mapped(a,out,n,CODE+GC_FUNCTION_OFFSET,code,sizeof code);
}
static int write_mock(void *ctx,uint64_t a,const void *src,size_t n){
    (void)ctx;writes++;
    if(a!=CODE+GC_FUNCTION_OFFSET+3||n!=8)return -1;
    if(fail_write==2|| (fail_write==1&&writes==1)){memcpy(code+3,src,3);return -1;}
    memcpy(code+3,src,n);return 0;
}
uint8_t *fixture_address(void){return fixture;}
static void reset(void){
    memcpy(code,fixture,sizeof code);memcpy(store,"ScriptStore",11);
    memset(header,0,sizeof header);memset(pool,0,sizeof pool);
    put64(pool_head,POOL);put32(pool_head+8,56);put32(pool_head+12,1);put64(pool,PROGRAM);
    put32(header+0x10,GC_PROGRAM_HASH);put32(header+0x18,111);put32(header+0x1c,GC_BUILD_ID);
    put64(header+0xe8,CODE);put32(header+0xf8,GC_CODE_SIZE);writes=fail_write=fail_read=0;
}
#define CHECK(x) do {if(!(x))return __LINE__;}while(0)
int run_test(int which){
    reset();struct gc_memory m={0,read_mock,write_mock,0};struct gc_target t={0};int on=-1;
    switch(which){
    case 0: CHECK(gc_validate_code(code,&on)==GC_OK&&on==0);break;
    case 1: CHECK(gc_set_stopped(&m,1,&t)==GC_OK&&t.on==1&&writes==1);CHECK(gc_validate_code(code,&on)==GC_OK&&on==1);break;
    case 2: memcpy(code+3,gc_override,8);CHECK(gc_set_stopped(&m,0,&t)==GC_OK&&t.on==0&&writes==1);CHECK(gc_equal(code,fixture,sizeof code));break;
    case 3: CHECK(gc_set_stopped(&m,0,&t)==GC_OK&&writes==0);break;
    case 4: memcpy(code+3,gc_override,8);CHECK(gc_set_stopped(&m,1,&t)==GC_OK&&writes==0);break;
    case 5: code[2]^=1;CHECK(gc_set_stopped(&m,1,&t)==GC_UNSUPPORTED&&writes==0);break;
    case 6: code[3]^=1;CHECK(gc_set_stopped(&m,1,&t)==GC_UNSUPPORTED&&writes==0);break;
    case 7: code[226]^=1;CHECK(gc_set_stopped(&m,1,&t)==GC_UNSUPPORTED&&writes==0);break;
    case 8: header[0x1c]^=1;CHECK(gc_set_stopped(&m,1,&t)==GC_UNSUPPORTED&&writes==0);break;
    case 9: header[0xf8]^=1;CHECK(gc_set_stopped(&m,1,&t)==GC_UNSUPPORTED&&writes==0);break;
    case 10: header[0x10]^=1;CHECK(gc_set_stopped(&m,1,&t)==GC_NOT_LOADED&&writes==0);break;
    case 11: store[0]^=1;CHECK(gc_set_stopped(&m,1,&t)==GC_UNSUPPORTED&&writes==0);break;
    case 12: put32(pool_head+12,2049);CHECK(gc_set_stopped(&m,1,&t)==GC_UNSUPPORTED&&writes==0);break;
    case 13: put32(pool_head+12,2);put64(pool+56,PROGRAM);CHECK(gc_set_stopped(&m,1,&t)==GC_AMBIGUOUS&&writes==0);break;
    case 14: fail_read=1;CHECK(gc_set_stopped(&m,1,&t)==GC_READ_ERROR&&writes==0);break;
    case 15: fail_write=1;CHECK(gc_set_stopped(&m,1,&t)==GC_WRITE_ERROR&&writes==2);CHECK(gc_equal(code,fixture,sizeof code));break;
    case 16: fail_write=2;CHECK(gc_set_stopped(&m,1,&t)==GC_ROLLBACK_ERROR&&writes==2);break;
    case 17: CHECK(gc_set_stopped(&m,2,&t)==GC_UNSUPPORTED&&writes==0);break;
    case 18: put64(header+0xe8,0x800000000000ULL-1);CHECK(gc_set_stopped(&m,1,&t)==GC_UNSUPPORTED&&writes==0);break;
    case 19: CHECK(gc_find(&m,&t)==GC_OK);put64(pool,0);CHECK(gc_set_stopped(&m,1,&t)==GC_NOT_LOADED&&writes==0);break;
    default:return -1;
    }return 0;
}
