#include "garage_autosave_hook.c"
volatile struct am_owned am_data;
volatile uint64_t am_generation,am_filename;
volatile uint32_t am_active,am_operation;
static uint8_t buffer[4096];static int calls,result,mutate;static const struct am_request *seen;
static int original(const struct am_request *p){calls++;seen=p;if(mutate==1)am_generation+=2;if(mutate==2)am_operation=0;if(mutate==3)am_active=0;return result;}
void *memcpy(void *d,const void *s,size_t n){uint8_t *a=d;const uint8_t *b=s;for(size_t i=0;i<n;i++)a[i]=b[i];return d;}
void *memset(void *d,int c,size_t n){uint8_t *p=d;for(size_t i=0;i<n;i++)p[i]=(uint8_t)c;return d;}
uint8_t *autosave_digest(void){return (uint8_t *)am_data.saved.hash;}
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
int run_autosave_test(unsigned id){
 memset((void *)&am_data,0,sizeof am_data);am_data.get=original;am_data.set=original;
 am_generation=2;am_filename=0x3531303043524153ULL;am_active=1;am_operation=6;calls=result=mutate=0;seen=0;
 for(unsigned i=0;i<sizeof buffer;i++)buffer[i]=(uint8_t)(i*13+7);
 struct am_descriptor d={buffer,sizeof buffer,0};struct am_request p={0x12345678,0,&d};
 switch(id){
 case 0:CHECK(!am_set(&p)&&calls==1&&seen==&p);CHECK(am_data.saved.sequence==2&&am_data.saved.generation==2&&am_data.saved.size==4096&&am_data.saved.user==p.user&&am_data.saved.active==1);break;
 case 1:am_operation=3;CHECK(!am_get(&p)&&calls==1&&seen==&p);CHECK(am_data.loaded.sequence==2&&!am_data.saved.sequence);break;
 case 2:result=-123;CHECK(am_set(&p)==-123&&calls==1&&!am_data.saved.sequence);break;
 case 3:d.size=0x170;CHECK(!am_set(&p)&&calls==1&&!am_data.saved.sequence);break;
 case 4:d.size=0x200001;CHECK(!am_set(&p)&&calls==1&&!am_data.saved.sequence);break;
 case 5:d.offset=1;CHECK(!am_set(&p)&&calls==1&&!am_data.saved.sequence);break;
 case 6:am_operation=5;CHECK(!am_set(&p)&&calls==1&&!am_data.saved.sequence);break;
 case 7:am_filename=0x3930303043524153ULL;CHECK(!am_set(&p)&&calls==1&&!am_data.saved.sequence);break;
 case 8:am_generation=3;CHECK(!am_set(&p)&&calls==1&&!am_data.saved.sequence);break;
 case 9:mutate=1;CHECK(!am_set(&p)&&calls==1&&!am_data.saved.sequence);break;
 case 10:mutate=2;CHECK(!am_set(&p)&&calls==1&&!am_data.saved.sequence);break;
 case 11:am_active=0;CHECK(!am_set(&p)&&am_data.saved.sequence==2&&!am_data.saved.active);break;
 case 12:mutate=3;CHECK(!am_set(&p)&&am_data.saved.sequence==2&&am_data.saved.active==1);break;
 case 13:p.user=0xffffffff;CHECK(!am_set(&p)&&calls==1&&!am_data.saved.sequence);break;
 case 14:p.data=0;CHECK(!am_set(&p)&&calls==1&&!am_data.saved.sequence);break;
 case 15:CHECK(!am_set(&p)&&!am_set(&p)&&am_data.saved.sequence==4&&calls==2);break;
 default:return -1;
 }
 return 0;
}
#include "garage_autosave.h"
static uint8_t arena[AM_SIZE],got[16],api_code[7][1024];static int nwrite,failwrite;
static int rd_api(void *ctx,uint64_t a,void *p,size_t n){(void)ctx;if(a==0x400000+AM_GOT&&n==16){gm_copy(p,got,n);return 0;}if(a>=0x400000+AM_RVA&&a+n<=0x400000+AM_RVA+AM_SIZE){gm_copy(p,arena+(a-0x400000-AM_RVA),n);return 0;}for(unsigned i=0;i<7;i++){const struct am_fragment *f=&am_fragments[i];if(a>=0x400000+f->rva&&a+n<=0x400000+f->rva+f->size){gm_copy(p,api_code[i]+a-0x400000-f->rva,n);return 0;}}return -1;}
static int wr_api(void *ctx,uint64_t a,const void *p,size_t n){(void)ctx;uint8_t *out=0;if(a==0x400000+AM_GOT&&n==16)out=got;else if(a>=0x400000+AM_RVA&&a+n<=0x400000+AM_RVA+AM_SIZE)out=arena+(a-0x400000-AM_RVA);if(!out)for(unsigned i=0;i<7;i++){const struct am_fragment *f=&am_fragments[i];if(a>=0x400000+f->rva&&a+n<=0x400000+f->rva+f->size)out=api_code[i]+a-0x400000-f->rva;}if(!out)return -1;nwrite++;if(nwrite==failwrite){gm_copy(out,p,n/2);return -1;}gm_copy(out,p,n);return 0;}
int run_autosave_install_test(unsigned id){
 (void)gc_set_stopped;(void)gm_install_stopped;(void)gm_lock_install_stopped;(void)gm_row_state_stopped;
 memset(arena,0,sizeof arena);memset(api_code,0,sizeof api_code);gm_u64(got,0x800db0f90ULL);gm_u64(got+8,0x800db10d0ULL);nwrite=failwrite=0;
 struct gc_memory m={0,rd_api,wr_api,0x400000};struct am_snapshot s={0};
 switch(id){
 case 0:CHECK(!am_install_stopped(&m,0x800db0f90ULL,0x800db10d0ULL)&&gc_u64(got)==m.base+AM_GET&&gc_u64(got+8)==m.base+AM_SET);break;
 case 1:CHECK(!am_install_stopped(&m,0x800db0f90ULL,0x800db10d0ULL));nwrite=0;CHECK(!am_install_stopped(&m,0x800db0f90ULL,0x800db10d0ULL)&&!nwrite);break;
 case 2:got[0]^=1;CHECK(am_install_stopped(&m,0x800db0f90ULL,0x800db10d0ULL)==GC_UNSUPPORTED&&!nwrite);break;
 case 3:arena[24]=1;CHECK(am_install_stopped(&m,0x800db0f90ULL,0x800db10d0ULL)==GC_UNSUPPORTED&&!nwrite);break;
 case 4:failwrite=10;CHECK(am_install_stopped(&m,0x800db0f90ULL,0x800db10d0ULL)==GC_WRITE_ERROR&&gc_u64(got)==0x800db0f90ULL&&gc_u64(got+8)==0x800db10d0ULL);break;
 case 5:failwrite=4;CHECK(am_install_stopped(&m,0x800db0f90ULL,0x800db10d0ULL)==GC_WRITE_ERROR&&gc_u64(got)==0x800db0f90ULL);failwrite=0;CHECK(!am_install_stopped(&m,0x800db0f90ULL,0x800db10d0ULL));break;
 case 6:CHECK(!am_install_stopped(&m,0x800db0f90ULL,0x800db10d0ULL));api_code[1][1]^=1;nwrite=0;CHECK(am_install_stopped(&m,0x800db0f90ULL,0x800db10d0ULL)==GC_UNSUPPORTED&&!nwrite);break;
 case 7:CHECK(am_read(&m,0,&s)==GC_NOT_LOADED);gm_u64(arena+0x20,1);CHECK(am_read(&m,0,&s)==GC_NOT_LOADED);break;
 case 8:gm_u64(arena+0x60,2);gm_u64(arena+0x68,4);gm_u64(arena+0x70,4096);gm_u32(arena+0x78,0x12345678);gm_u32(arena+0x7c,1);CHECK(!am_read(&m,1,&s)&&s.sequence==2&&s.generation==4&&s.size==4096&&s.user==0x12345678&&s.active==1);break;
 case 9:gm_u64(arena+0x20,2);gm_u64(arena+0x30,0x200001);CHECK(am_read(&m,0,&s)==GC_UNSUPPORTED);break;
 case 10:s.generation=2;s.active=1;CHECK(am_save_choice(&s,4,4,1,0)==1);break;
 case 11:s.generation=4;s.active=0;CHECK(am_save_choice(&s,4,2,1,1)==-1&&am_save_choice(&s,4,4,0,1)==-1);break;
 case 12:s.generation=4;s.active=0;CHECK(am_save_choice(&s,4,4,1,1)==1&&am_save_choice(&s,4,4,1,0)==0);break;
 case 13:s.generation=2;s.active=0;CHECK(am_save_choice(&s,4,4,1,1)==0);break;
 default:return -1;
 }
 return 0;
}
