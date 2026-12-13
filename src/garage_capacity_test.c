/* Freestanding tests: the runner supplies the owner's 227-byte function.
 * No extracted game code or save data is included in this repository. */
#include "garage_capacity.h"
#include "phone_assignment.h"
#include "registration_limit.h"
#include "garage_shop.h"
static uint8_t shop_fixture[3506],shop_builder[560],shop_list[2946];
static uint8_t registration_fixture[GR_FUNCTION_SIZE],registration_code[GR_FUNCTION_SIZE],registration_header[256];
static const uint64_t REG_PROGRAM=0x800000,REG_CODE=0x900000;
static int fail_read_after_at;
static uint8_t phone_fixture[2155],phone_badge[848],phone_list[1307],phone_header[256];
static int fail_at;
static const uint64_t PHONE_PROGRAM=0x400000,PHONE_CODE=0x500000;
static uint8_t fixture[GC_FUNCTION_SIZE],code[GC_FUNCTION_SIZE],store[11],pool_head[16],pool[168],header[256];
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
    if(fail_read_after_at&&writes==fail_read_after_at){fail_read_after_at=0;return -1;}
    if(!mapped(a,out,n,GC_STORE_NAME_RVA,store,sizeof store))return 0;
    if(!mapped(a,out,n,GC_POOL_RVA,pool_head,sizeof pool_head))return 0;
    if(!mapped(a,out,n,POOL,pool,sizeof pool))return 0;
    if(!mapped(a,out,n,PROGRAM,header,sizeof header))return 0;
    if(!mapped(a,out,n,PHONE_PROGRAM,phone_header,sizeof phone_header))return 0;
    if(!mapped(a,out,n,REG_PROGRAM,registration_header,sizeof registration_header))return 0;
    if(!mapped(a,out,n,REG_CODE+GR_FUNCTION_OFFSET,registration_code,sizeof registration_code))return 0;
    if(!mapped(a,out,n,REG_CODE+gs_functions[0],shop_builder,sizeof shop_builder))return 0;
    if(!mapped(a,out,n,REG_CODE+gs_functions[1],shop_list,sizeof shop_list))return 0;
    if(!mapped(a,out,n,PHONE_CODE+0x1A341D,phone_badge,sizeof phone_badge))return 0;
    if(!mapped(a,out,n,PHONE_CODE+0x28A5F8,phone_list,sizeof phone_list))return 0;
    return mapped(a,out,n,CODE+GC_FUNCTION_OFFSET,code,sizeof code);
}
static int write_mock(void *ctx,uint64_t a,const void *src,size_t n){
    (void)ctx;writes++;
    for(unsigned i=0;i<2;i++)if(a==REG_CODE+gs_offsets[i]&&n==9){
        uint8_t *p=(i?shop_list:shop_builder)+gs_offsets[i]-gs_functions[i];
        if(fail_write==2||writes==fail_at){memcpy(p,src,4);return -1;}
        memcpy(p,src,9);return 0;
    }
    for(unsigned i=0;i<2;i++)if(a==REG_CODE+gr_offsets[i]&&n==3){
        uint8_t *p=registration_code+gr_offsets[i]-GR_FUNCTION_OFFSET;
        if(fail_write==2||writes==fail_at){memcpy(p,src,2);return -1;}
        memcpy(p,src,3);return 0;
    }
    for(unsigned i=0;i<3;i++)if(a==PHONE_CODE+gp_offsets[i]&&n==1){
        uint8_t *p=i<2?phone_badge+gp_offsets[i]-0x1A341D:phone_list+gp_offsets[i]-0x28A5F8;
        *p=*(const uint8_t *)src; /* failure can occur after memory changed */
        return fail_write==2||writes==fail_at?-1:0;
    }
    if(a!=CODE+GC_FUNCTION_OFFSET+3||n!=8)return -1;
    if(fail_write==2|| (fail_write==1&&writes==1)){memcpy(code+3,src,3);return -1;}
    memcpy(code+3,src,n);return 0;
}
uint8_t *fixture_address(void){return fixture;}
uint8_t *phone_fixture_address(void){return phone_fixture;}
uint8_t *registration_fixture_address(void){return registration_fixture;}
uint8_t *shop_fixture_address(void){return shop_fixture;}
static void reset(void){
    memcpy(code,fixture,sizeof code);memcpy(store,"ScriptStore",11);
    memset(header,0,sizeof header);memset(pool,0,sizeof pool);
    put64(pool_head,POOL);put32(pool_head+8,56);put32(pool_head+12,1);put64(pool,PROGRAM);
    put32(header+0x10,GC_PROGRAM_HASH);put32(header+0x18,111);put32(header+0x1c,GC_BUILD_ID);
    put64(header+0xe8,CODE);put32(header+0xf8,GC_CODE_SIZE);writes=fail_write=fail_read=fail_at=0;
    memcpy(phone_badge,phone_fixture,848);memcpy(phone_list,phone_fixture+848,1307);memset(phone_header,0,sizeof phone_header);
    put32(phone_header+0x10,GP_PROGRAM_HASH);put32(phone_header+0x18,111);put32(phone_header+0x1c,GC_BUILD_ID);
    put64(phone_header+0xe8,PHONE_CODE);put32(phone_header+0xf8,GP_CODE_SIZE);
    memcpy(registration_code,registration_fixture,sizeof registration_code);memset(registration_header,0,sizeof registration_header);
    put32(registration_header+0x10,GR_PROGRAM_HASH);put32(registration_header+0x18,111);put32(registration_header+0x1c,GC_BUILD_ID);
    put64(registration_header+0xe8,REG_CODE);put32(registration_header+0xf8,GR_CODE_SIZE);fail_read_after_at=0;
    memcpy(shop_builder,shop_fixture,560);memcpy(shop_list,shop_fixture+560,2946);
}
#define CHECK(x) do {if(!(x))return __LINE__;}while(0)
int run_test(int which){
    reset();struct gc_memory m={0,read_mock,write_mock,0};struct gc_target t={0};int on=-1;
    struct gp_target phone={0};
    struct gr_target registration={0};
    struct gs_target shop={0};
    if(which>=20){put32(pool_head+12,2);put64(pool+56,PHONE_PROGRAM);}
    if(which>=41){put32(pool_head+12,3);put64(pool+112,REG_PROGRAM);}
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
    case 20: CHECK(gp_find(&m,&phone)==GC_OK&&phone.on==0);break;
    case 21: CHECK(gp_set_stopped(&m,1,&phone)==GC_OK&&phone.on==1&&writes==3);CHECK(gp_find(&m,&phone)==GC_OK&&phone.on==1);break;
    case 22: CHECK(gp_set_stopped(&m,1,&phone)==GC_OK);CHECK(gp_set_stopped(&m,0,&phone)==GC_OK);CHECK(gc_equal(phone_badge,phone_fixture,848)&&gc_equal(phone_list,phone_fixture+848,1307));break;
    case 23: phone_badge[0]^=1;CHECK(gp_set_stopped(&m,1,&phone)==GC_UNSUPPORTED&&writes==0);break;
    case 24: phone_list[1306]^=1;CHECK(gp_set_stopped(&m,1,&phone)==GC_UNSUPPORTED&&writes==0);break;
    case 25: phone_badge[gp_offsets[0]-0x1A341D]=gp_after[0];CHECK(gp_set_stopped(&m,1,&phone)==GC_UNSUPPORTED&&writes==0);break;
    case 26: case 27: case 28:
        fail_at=which-25;CHECK(gp_set_stopped(&m,1,&phone)==GC_WRITE_ERROR);CHECK(gp_find(&m,&phone)==GC_OK&&phone.on==0);break;
    case 29: fail_write=2;CHECK(gp_set_stopped(&m,1,&phone)==GC_ROLLBACK_ERROR);break;
    case 30: CHECK(garage_bundle_set_stopped(&m,1,&t,&phone)==GC_OK&&t.on==1&&phone.on==1&&writes==4);CHECK(garage_bundle_set_stopped(&m,0,&t,&phone)==GC_OK&&t.on==0&&phone.on==0);break;
    case 31: phone_list[3]^=1;CHECK(garage_bundle_set_stopped(&m,1,&t,&phone)==GC_UNSUPPORTED&&writes==0);break;
    case 32: case 33: case 34:
        fail_at=which-30;CHECK(garage_bundle_set_stopped(&m,1,&t,&phone)==GC_WRITE_ERROR);CHECK(gc_find(&m,&t)==GC_OK&&t.on==0);CHECK(gp_find(&m,&phone)==GC_OK&&phone.on==0);break;
    case 35: CHECK(garage_bundle_set_stopped(&m,1,&t,&phone)==GC_OK);writes=0;CHECK(garage_bundle_set_stopped(&m,1,&t,&phone)==GC_OK&&writes==0);break;
    case 36: phone_header[0x1c]^=1;CHECK(gp_set_stopped(&m,1,&phone)==GC_UNSUPPORTED&&writes==0);break;
    case 37: put64(pool,PHONE_PROGRAM);CHECK(gp_set_stopped(&m,1,&phone)==GC_AMBIGUOUS&&writes==0);break;
    case 38: put64(pool+56,0);CHECK(garage_bundle_set_stopped(&m,1,&t,&phone)==GC_NOT_LOADED&&writes==0);break;
    case 39: fail_read=1;CHECK(gp_set_stopped(&m,1,&phone)==GC_READ_ERROR&&writes==0);break;
    case 40: CHECK(gp_set_stopped(&m,2,&phone)==GC_UNSUPPORTED&&writes==0);break;
    case 41: CHECK(gr_find(&m,&registration)==GC_OK&&registration.on==0);break;
    case 42: CHECK(gr_set_stopped(&m,1,&registration)==GC_OK&&registration.on==1&&writes==2);CHECK(gr_find(&m,&registration)==GC_OK&&registration.on==1);break;
    case 43: CHECK(gr_set_stopped(&m,1,&registration)==GC_OK);CHECK(gr_set_stopped(&m,0,&registration)==GC_OK);CHECK(gc_equal(registration_code,registration_fixture,GR_FUNCTION_SIZE));break;
    case 44: CHECK(gr_set_stopped(&m,0,&registration)==GC_OK&&writes==0);CHECK(gr_set_stopped(&m,1,&registration)==GC_OK);writes=0;CHECK(gr_set_stopped(&m,1,&registration)==GC_OK&&writes==0);break;
    case 45: registration_code[0]^=1;CHECK(gr_set_stopped(&m,1,&registration)==GC_UNSUPPORTED&&writes==0);break;
    case 46: registration_header[0x1c]^=1;CHECK(gr_set_stopped(&m,1,&registration)==GC_UNSUPPORTED&&writes==0);break;
    case 47: memcpy(registration_code+gr_offsets[0]-GR_FUNCTION_OFFSET,gr_after,3);CHECK(gr_set_stopped(&m,1,&registration)==GC_UNSUPPORTED&&writes==0);break;
    case 48: case 49: fail_at=which-47;CHECK(gr_set_stopped(&m,1,&registration)==GC_WRITE_ERROR);CHECK(gc_equal(registration_code,registration_fixture,GR_FUNCTION_SIZE));break;
    case 50: fail_write=2;CHECK(gr_set_stopped(&m,1,&registration)==GC_ROLLBACK_ERROR);break;
    case 51: registration_header[0xf8]^=1;CHECK(gr_set_stopped(&m,1,&registration)==GC_UNSUPPORTED&&writes==0);break;
    case 52: put64(pool,REG_PROGRAM);CHECK(gr_set_stopped(&m,1,&registration)==GC_AMBIGUOUS&&writes==0);break;
    case 53: CHECK(gr_find(&m,&registration)==GC_OK);put64(pool+112,0);CHECK(gr_set_stopped(&m,1,&registration)==GC_NOT_LOADED&&writes==0);break;
    case 54: CHECK(gr_set_stopped(&m,2,&registration)==GC_UNSUPPORTED&&writes==0);break;
    case 55: CHECK(registration_bundle_set_stopped(&m,1,&t,&registration,&phone)==GC_OK&&t.on==0&&registration.on==1&&phone.on==1&&writes==5);CHECK(gc_equal(code,fixture,sizeof code));CHECK(registration_bundle_set_stopped(&m,0,&t,&registration,&phone)==GC_OK&&t.on==0&&registration.on==0&&phone.on==0);break;
    case 56: memcpy(code+3,gc_override,8);CHECK(registration_bundle_set_stopped(&m,1,&t,&registration,&phone)==GC_OK&&t.on==0&&registration.on==1&&phone.on==1);CHECK(gc_equal(code,fixture,sizeof code));break;
    case 57: phone_list[4]^=1;CHECK(registration_bundle_set_stopped(&m,1,&t,&registration,&phone)==GC_UNSUPPORTED&&writes==0);break;
    case 58: memcpy(code+3,gc_override,8);fail_at=2;CHECK(registration_bundle_set_stopped(&m,1,&t,&registration,&phone)==GC_WRITE_ERROR);CHECK(gc_find(&m,&t)==GC_OK&&t.on==1);CHECK(gr_find(&m,&registration)==GC_OK&&registration.on==0);break;
    case 59: case 60: case 61: fail_at=which-56;CHECK(registration_bundle_set_stopped(&m,1,&t,&registration,&phone)==GC_WRITE_ERROR);CHECK(gc_find(&m,&t)==GC_OK&&t.on==0);CHECK(gr_find(&m,&registration)==GC_OK&&registration.on==0);CHECK(gp_find(&m,&phone)==GC_OK&&phone.on==0);break;
    case 62: CHECK(garage_bundle_set_stopped(&m,1,&t,&phone)==GC_OK);writes=0;fail_at=2;CHECK(registration_bundle_set_stopped(&m,1,&t,&registration,&phone)==GC_WRITE_ERROR);CHECK(gc_find(&m,&t)==GC_OK&&t.on==1);CHECK(gp_find(&m,&phone)==GC_OK&&phone.on==1);CHECK(gr_find(&m,&registration)==GC_OK&&registration.on==0);break;
    case 63: CHECK(registration_bundle_set_stopped(&m,1,&t,&registration,&phone)==GC_OK);writes=0;CHECK(registration_bundle_set_stopped(&m,1,&t,&registration,&phone)==GC_OK&&writes==0);break;
    case 64: fail_read_after_at=1;CHECK(gr_set_stopped(&m,1,&registration)==GC_WRITE_ERROR);CHECK(gc_equal(registration_code,registration_fixture,GR_FUNCTION_SIZE));break;
    case 65: CHECK(gr_set_stopped(&m,1,&registration)==GC_OK);writes=0;fail_at=2;CHECK(gr_set_stopped(&m,0,&registration)==GC_WRITE_ERROR);CHECK(gr_find(&m,&registration)==GC_OK&&registration.on==1);break;
    case 66: CHECK(registration_bundle_set_stopped(&m,2,&t,&registration,&phone)==GC_UNSUPPORTED&&writes==0);break;
    case 67: put64(pool+112,0);CHECK(registration_bundle_set_stopped(&m,1,&t,&registration,&phone)==GC_NOT_LOADED&&writes==0);break;
    case 68: code[2]^=1;CHECK(registration_bundle_set_stopped(&m,1,&t,&registration,&phone)==GC_UNSUPPORTED&&writes==0);break;
    case 69: fail_read=1;CHECK(registration_bundle_set_stopped(&m,1,&t,&registration,&phone)==GC_READ_ERROR&&writes==0);break;
    case 70: CHECK(gs_find(&m,&shop)==GC_OK&&!shop.on);break;
    case 71: CHECK(gs_set_stopped(&m,1,&shop)==GC_OK&&shop.on&&writes==2);CHECK(gs_find(&m,&shop)==GC_OK&&shop.on);break;
    case 72: CHECK(gs_set_stopped(&m,1,&shop)==GC_OK);CHECK(gs_set_stopped(&m,0,&shop)==GC_OK);CHECK(gc_equal(shop_builder,shop_fixture,560)&&gc_equal(shop_list,shop_fixture+560,2946));break;
    case 73: shop_builder[0]^=1;CHECK(gs_set_stopped(&m,1,&shop)==GC_UNSUPPORTED&&!writes);break;
    case 74: shop_list[2945]^=1;CHECK(gs_set_stopped(&m,1,&shop)==GC_UNSUPPORTED&&!writes);break;
    case 75: memcpy(shop_builder+gs_offsets[0]-gs_functions[0],gs_after,9);CHECK(gs_set_stopped(&m,1,&shop)==GC_UNSUPPORTED&&!writes);break;
    case 76: case 77: fail_at=which-75;CHECK(gs_set_stopped(&m,1,&shop)==GC_WRITE_ERROR);CHECK(gs_find(&m,&shop)==GC_OK&&!shop.on);break;
    case 78: fail_read_after_at=1;CHECK(gs_set_stopped(&m,1,&shop)==GC_WRITE_ERROR);CHECK(gs_find(&m,&shop)==GC_OK&&!shop.on);break;
    case 79: fail_write=2;CHECK(gs_set_stopped(&m,1,&shop)==GC_ROLLBACK_ERROR);break;
    case 80: CHECK(garage_full_set_stopped(&m,1,&t,&registration,&phone,&shop)==GC_OK&&shop.on&&registration.on&&phone.on&&!t.on);CHECK(garage_full_set_stopped(&m,0,&t,&registration,&phone,&shop)==GC_OK&&!shop.on&&!registration.on&&!phone.on);break;
    case 81: phone_list[0]^=1;CHECK(garage_full_set_stopped(&m,1,&t,&registration,&phone,&shop)==GC_UNSUPPORTED&&!writes);break;
    case 82: case 83: case 84: case 85: case 86: case 87: case 88:
        fail_at=which-81;CHECK(garage_full_set_stopped(&m,1,&t,&registration,&phone,&shop)==GC_WRITE_ERROR);
        CHECK(gs_find(&m,&shop)==GC_OK&&!shop.on);CHECK(gr_find(&m,&registration)==GC_OK&&!registration.on);CHECK(gp_find(&m,&phone)==GC_OK&&!phone.on);break;
    case 89: CHECK(garage_full_set_stopped(&m,1,&t,&registration,&phone,&shop)==GC_OK);writes=0;CHECK(garage_full_set_stopped(&m,1,&t,&registration,&phone,&shop)==GC_OK&&!writes);break;
    case 90: CHECK(garage_full_set_stopped(&m,2,&t,&registration,&phone,&shop)==GC_UNSUPPORTED&&!writes);break;
    case 91: memcpy(code+3,gc_override,8);CHECK(garage_full_set_stopped(&m,1,&t,&registration,&phone,&shop)==GC_OK&&!t.on&&shop.on);break;
    default:return -1;
    }return 0;
}
