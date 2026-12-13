#include "garage_activation.h"
#include "garage_load.h"
#include "garage_receipt.h"
#include "garage_sha256.h"
static uint8_t fixture[512],function[512],owned[GL_SIZE],hash_input[1048576],hash_output[32];
static uint8_t loadcode[sizeof gl_hook_code];
static int writes,fail_at,readfail;
static uint32_t operation;static uint8_t pendingflag;
void *memcpy(void *d,const void *s,size_t n){gm_copy(d,s,n);return d;}
void *memset(void *d,int c,size_t n){uint8_t *p=d;for(size_t i=0;i<n;i++)p[i]=(uint8_t)c;return d;}
uint8_t *load_fixture(void){return fixture;}
uint8_t *hash_buffer(void){return hash_input;}
uint8_t *hash_result(void){return hash_output;}
void hash_run(unsigned n,unsigned chunk){struct gh_sha256 s;gh_init(&s);for(unsigned p=0;p<n;){unsigned take=n-p;if(take>chunk)take=chunk;gh_update(&s,hash_input+p,take);p+=take;}gh_final(&s,hash_output);}
static uint8_t *map(uint64_t a,size_t n){a-=0x400000;if(a==0xC359740&&n==4)return (uint8_t *)&operation;if(a==0xC342D72&&n==1)return &pendingflag;if(a==GL_CODE&&n<=sizeof loadcode)return loadcode;if(a==GL_SITE&&n<=512)return function;if(a>=GL_RVA&&a+n<=GL_RVA+GL_SIZE)return owned+(size_t)(a-GL_RVA);return 0;}
static int rd(void *ctx,uint64_t a,void *p,size_t n){(void)ctx;uint8_t *v=map(a,n);if(!v||readfail)return -1;gm_copy(p,v,n);return 0;}
static int wr(void *ctx,uint64_t a,const void *p,size_t n){(void)ctx;uint8_t *v=map(a,n);if(!v)return -1;writes++;if(writes==fail_at){gm_copy(v,p,n/2);return -1;}gm_copy(v,p,n);return 0;}
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
int run_activation_test(unsigned id){
 (void)gc_set_stopped;(void)gm_install_stopped;(void)gm_lock_install_stopped;(void)gm_row_state_stopped;(void)gl_operation;
 struct ga_state a={0};struct ga_key k={2,1,2,3};struct gc_memory m={0,rd,wr,0x400000};struct gl_event event={0};
 memset(owned,0,sizeof owned);memset(loadcode,0,sizeof loadcode);gm_copy(function,fixture,512);writes=fail_at=readfail=0;operation=0;pendingflag=0;
 struct gd_image im={8388608,{1,2,3}},other=im;uint8_t receipt[56];gd_encode(receipt,0x12345678,8,&im);
 switch(id){
 case 0:CHECK(!ga_want(&a,13));CHECK(ga_observe(&a,&k));CHECK(ga_want(&a,13));CHECK(!ga_want(&a,12));break;
 case 1:ga_observe(&a,&k);CHECK(!ga_request(&a,1,1,0,12,1));CHECK(!a.manual);break;
 case 2:ga_observe(&a,&k);a.armed=1;CHECK(ga_request(&a,1,1,0,12,1));CHECK(ga_want(&a,12)&&!a.armed);break;
 case 3:ga_observe(&a,&k);a.manual=a.armed=1;k.generation+=2;CHECK(ga_observe(&a,&k));CHECK(!a.manual&&!a.armed&&!ga_want(&a,12));break;
 case 4:ga_observe(&a,&k);a.manual=a.armed=1;ga_loading(&a);CHECK(!a.valid&&!a.manual&&!a.armed);break;
 case 5:ga_observe(&a,&k);a.manual=1;CHECK(!ga_observe(&a,&k)&&a.manual);break;
 case 6:ga_observe(&a,&k);a.manual=a.armed=1;k.phone++;CHECK(ga_observe(&a,&k)&&!a.manual&&!a.armed);break;
 case 7:ga_observe(&a,&k);a.armed=1;CHECK(!ga_request(&a,0,1,0,12,1)&&!ga_request(&a,1,0,0,12,1)&&!ga_request(&a,1,1,1,12,1)&&!ga_request(&a,1,1,0,13,1)&&!ga_request(&a,1,1,0,12,0));break;
 case 8:CHECK(gl_install_stopped(&m)==0&&writes==3);CHECK(gc_u32(owned)==GL_MAGIC);break;
 case 9:CHECK(!gl_install_stopped(&m));writes=0;CHECK(!gl_install_stopped(&m)&&!writes);break;
 case 10:function[100]^=1;CHECK(gl_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
 case 11:owned[99]=1;CHECK(gl_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
 case 12:readfail=1;CHECK(gl_install_stopped(&m)==GC_READ_ERROR&&!writes);break;
 case 13:fail_at=3;CHECK(gl_install_stopped(&m)==GC_WRITE_ERROR&&gc_equal(function,fixture,512));break;
 case 14:fail_at=2;CHECK(gl_install_stopped(&m)==GC_WRITE_ERROR&&gc_equal(function,fixture,512));fail_at=0;CHECK(!gl_install_stopped(&m));break;
 case 15:CHECK(!gl_install_stopped(&m));loadcode[1]^=1;writes=0;CHECK(gl_install_stopped(&m)==GC_UNSUPPORTED&&!writes);break;
 case 16:CHECK(!gl_read(&m,&event)&&!event.sequence&&event.slot==16);gm_u32(owned+0x5C,1);CHECK(!gl_read(&m,&event)&&event.active);break;
 case 17:gm_u64(owned+0x40,1);CHECK(gl_read(&m,&event)==GC_NOT_LOADED);break;
 case 18:gm_u64(owned+0x40,2);gm_copy(owned+0x50,(const uint8_t *)"SARC0002",8);gm_u32(owned+0x58,0x12345678);CHECK(!gl_read(&m,&event)&&event.slot==2&&event.user==0x12345678&&!event.active);break;
 case 19:gm_u64(owned+0x40,2);gm_copy(owned+0x50,(const uint8_t *)"SARC0016",8);gm_u32(owned+0x58,0x12345678);CHECK(gl_read(&m,&event)==GC_UNSUPPORTED);break;
 case 20:CHECK(gd_matches(receipt,0x12345678,8,&im)&&gd_equal(&im,&other));break;
 case 21:CHECK(!gd_matches(receipt,0x12345678,2,&im)&&!gd_matches(receipt,0x12345679,8,&im));break;
 case 22:other.hash[31]^=1;CHECK(!gd_equal(&im,&other)&&!gd_matches(receipt,0x12345678,8,&other));break;
 case 23:other.size++;CHECK(!gd_equal(&im,&other)&&!gd_matches(receipt,0x12345678,8,&other));break;
 case 24:receipt[12]=1;CHECK(!gd_matches(receipt,0x12345678,8,&im));break;
 case 25:CHECK(!gd_key(0,8)&&!gd_key(0xffffffff,8)&&gd_key(0x12345678,15)&&!gd_key(0x12345678,16));break;
 case 26:CHECK(gl_slot((const uint8_t *)"SARC0015")==15&&gl_slot((const uint8_t *)"SARC0000")==0&&gl_slot((const uint8_t *)"SARC0a02")<0&&gl_slot((const uint8_t *)"PARC0002")<0);break;
 case 27:{uint32_t kind=99;uint8_t pending=99;CHECK(!gl_activity(&m,&kind,&pending)&&!kind&&!pending);break;}
 case 28:{uint32_t kind=0;uint8_t pending=0;operation=3;pendingflag=1;CHECK(!gl_activity(&m,&kind,&pending)&&kind==3&&pending==1);break;}
 case 29:{uint32_t kind=0;uint8_t pending=0;operation=33;CHECK(gl_activity(&m,&kind,&pending)==GC_NOT_LOADED);operation=0;pendingflag=2;CHECK(gl_activity(&m,&kind,&pending)==GC_NOT_LOADED);break;}
 case 30:{uint32_t kind=0;uint8_t pending=0;readfail=1;CHECK(gl_activity(&m,&kind,&pending)==GC_READ_ERROR);break;}
 default:return -1;
 }
 return 0;
}
