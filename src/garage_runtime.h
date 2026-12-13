/* Included after VI-Patch's memory, pad and own-block helpers. */
#ifndef VIP_GARAGE_RUNTIME_H
#define VIP_GARAGE_RUNTIME_H
#include "garage_count.h"
#include "garage_shop.h"
#include "garage_menu.h"
static uint64_t g_garage_manager;
static pid_t g_garage_pid;
static struct gn_snapshot g_garage_last;
static unsigned g_garage_stable;
static int g_garage_menu,g_garage_manual,g_garage_noted;
static int64_t g_garage_scan_at;
static char g_garage_title[160];
static int garage_phys_read(void *ctx,uint64_t a,void *p,size_t n){(void)ctx;return phys_rw(a,p,n,0);}
static int garage_phys_write(void *ctx,uint64_t a,const void *p,size_t n){(void)ctx;return phys_rw(a,(void *)p,n,1);}
static int garage_pause(void){uint8_t p=0;return !rc_rd(g_base+RVA_TIMEFLAGS+1,&p,1)&&p;}
static int garage_stop(void){
    if(find_gta()!=g_pid||gc_process_state()<0||gc_process_state()==4||!garage_pause())return -1;
    if(kill(g_pid,SIGSTOP))return -1;
    for(unsigned i=0;i<50;i++){if(gc_process_state()==4){if(garage_pause())return 0;kill(g_pid,SIGCONT);return -1;}usleep(2000);}
    kill(g_pid,SIGCONT);return -1;
}
static int garage_same_load(const struct gn_snapshot *a,const struct gn_snapshot *b){
    return a->manager==b->manager&&a->context==b->context&&a->inventory==b->inventory&&a->table==b->table&&a->handle==b->handle;
}
static int garage_snapshot(const struct gc_memory *m,const struct gc_target *story,struct gn_snapshot *out){
    uint64_t type=story->program+0x475658u,hash=0;
    if(m->read(m->ctx,type+0x10,&hash,8)||hash!=0x2C8CD7BD1508EAF5ULL)return GC_UNSUPPORTED;
    if(g_garage_manager&&!gn_read(m,g_garage_manager,type,out))return GC_OK;
    g_garage_manager=0;
    if(now_ms()<g_garage_scan_at)return GC_NOT_LOADED;
    g_garage_scan_at=now_ms()+5000;
    int mib[4]={CTL_KERN,KERN_PROC,KERN_PROC_VMMAP,g_pid};size_t bytes=0;
    if(sysctl(mib,4,NULL,&bytes,NULL,0)||!bytes||bytes>32*1024*1024)return GC_READ_ERROR;
    uint8_t *maps=malloc(bytes);uint64_t *chunk=malloc(65536);
    if(!maps||!chunk){free(maps);free(chunk);return GC_READ_ERROR;}
    int result=GC_NOT_LOADED;size_t scanned=0;
    if(sysctl(mib,4,maps,&bytes,NULL,0)){result=GC_READ_ERROR;goto done;}
    for(size_t pos=0;pos+sizeof(int)<=bytes;){
        struct kinfo_vmentry *v=(void *)(maps+pos);
        if(v->kve_structsize<140||(size_t)v->kve_structsize>bytes-pos){result=GC_UNSUPPORTED;break;}
        if((v->kve_protection&1)&&v->kve_start>=0xF000000000ULL&&v->kve_end<=0xF100000000ULL){
            for(uint64_t at=v->kve_start;at<v->kve_end&&scanned<32*1024*1024;at+=65536){
                size_t take=v->kve_end-at;if(take>65536)take=65536;scanned+=take;
                if(m->read(m->ctx,at,chunk,take))continue;
                for(size_t j=0;j<take/8;j++)if((chunk[j]&0x00FFFFFFFFFFFFFFULL)==type){
                    struct gn_snapshot candidate={0};
                    if(!gn_read(m,at+j*8,type,&candidate)){
                        if(result==GC_OK){result=GC_AMBIGUOUS;goto done;}
                        *out=candidate;result=GC_OK;
                    }
                }
            }
        }
        pos+=v->kve_structsize;
    }
done:
    free(maps);free(chunk);
    if(result==GC_OK){g_garage_manager=out->manager;lg("Garage count: manager=%llx count=%u handle=%x",(unsigned long long)out->manager,out->count,out->handle);}
    return result;
}
/* Refresh only the owned row; never write another game's row or saved setting. */
static int garage_row_stopped(const struct gc_memory *m,const char *title,int enabled,int interactive){
    uint8_t text[160]={0};size_t n=strlen(title);if(n>=sizeof text)return GC_UNSUPPORTED;
    memcpy(text,title,n);
    uint32_t value=enabled!=0;uint8_t flags=interactive?1:5;
    if(gm_checked_write(m,m->base+GM_TITLE_BUF,text,sizeof text)||
       gm_checked_write(m,m->base+GM_VALUE,&value,4)||
       gm_checked_write(m,m->base+GM_DESCRIPTOR+0x46,&flags,1))return GC_WRITE_ERROR;
    uint64_t root=0,groups=0;uint32_t count=0;
    if(m->read(m->ctx,m->base+0xE7C7218u,&root,8)||!gc_pointer(root)||
       m->read(m->ctx,root+0x21C,&count,4)||count>64||
       m->read(m->ctx,root+0x220,&groups,8)||!gc_pointer(groups))return GC_OK;
    for(unsigned i=0;i<count;i++){
        uint8_t group[32];if(m->read(m->ctx,groups+i*32,group,32))return GC_READ_ERROR;
        uint32_t rows=gc_u32(group+4);uint64_t arr=gc_u64(group+8);
        if(rows>128||!gc_pointer(arr))continue;
        for(unsigned j=0;j<rows;j++){
            uint64_t p=0;uint8_t row[0x70];
            if(m->read(m->ctx,arr+j*8,&p,8)||!gc_pointer(p)||m->read(m->ctx,p,row,sizeof row))continue;
            if(gc_u64(row)!=m->base+0xA0E0F00u||gc_u32(row+0x1C)!=GM_TITLE_KEY||gc_u64(row+0x50)!=m->base+GM_VALUE)continue;
            uint8_t on=(uint8_t)value,active=interactive!=0;
            if(gm_checked_write(m,p+0x68,&on,1)||gm_checked_write(m,p+0x3A,&active,1))return GC_WRITE_ERROR;
        }
    }
    return GC_OK;
}
static void garage_tick(void){
    if(!g_game)return;
    if(g_garage_pid!=g_pid){
        g_garage_pid=g_pid;g_garage_manager=0;g_garage_scan_at=0;g_garage_stable=0;
        g_garage_menu=g_garage_manual=g_garage_noted=0;
        memset(&g_garage_last,0,sizeof g_garage_last);g_garage_title[0]=0;
    }
    struct gc_memory m={0,gc_read_game,gc_write_game,g_base},ui={0,garage_phys_read,garage_phys_write,g_base};
    struct gc_target story={0};struct gr_target reg={0};struct gp_target phone={0};struct gs_target shop={0};
    struct gn_snapshot snapshot={0};
    int ready=!gc_find(&m,&story)&&!gr_find(&m,&reg)&&!gp_find(&m,&phone)&&!gs_find(&m,&shop)&&
        !garage_snapshot(&m,&story,&snapshot);
    if(ready){
        if(garage_same_load(&snapshot,&g_garage_last)&&snapshot.count==g_garage_last.count&&snapshot.fingerprint==g_garage_last.fingerprint){if(g_garage_stable<3)g_garage_stable++;}
        else g_garage_stable=0;
        if(!garage_same_load(&snapshot,&g_garage_last))g_garage_manual=0;
        g_garage_last=snapshot;
    }else g_garage_stable=0;
    int paused=garage_pause();
    if(!g_garage_menu&&g_own&&vireq_here()&&paused){
        if(!garage_stop()){
            int r=gm_install_stopped(&ui),resume=kill(g_pid,SIGCONT);
            lg("Garage menu: install=%d resume=%d",r,resume);
            if(!r&&!resume)g_garage_menu=1;
            else {if(!g_garage_noted)notify("Garage menu unavailable (%d); unchanged",r);g_garage_noted=1;return;}
        }
    }
    int enabled=ready&&reg.on&&phone.on&&shop.on&&!story.on;
    uint32_t request=0;
    if(g_garage_menu&&paused)rc_rd(g_base+GM_VALUE,&request,4);
    if(g_garage_menu&&ready&&g_garage_stable>=1&&!enabled&&snapshot.count<=12&&request&&paused){
        uint32_t zero=0;phys_rw(g_base+GM_VALUE,&zero,4,1);
        g_garage_manual=1;
        lg("Garage: Enable selected from the warning/status row");
    }
    int want=ready&&g_garage_stable>=1&&(snapshot.count>12||g_garage_manual);
    if(want&&!enabled&&paused){
        if(!garage_stop()){
            /* Recount the same loaded inventory while stopped before applying. */
            struct gn_snapshot now={0};int r=gn_read(&m,snapshot.manager,story.program+0x475658u,&now);
            if(!r&&garage_same_load(&now,&snapshot)&&now.count==snapshot.count&&now.fingerprint==snapshot.fingerprint)
                r=garage_full_set_stopped(&m,1,&story,&reg,&phone,&shop);
            else if(!r)r=GC_READ_ERROR;
            int resume=kill(g_pid,SIGCONT);
            lg("Garage: enable count=%u auto=%d result=%d resume=%d",snapshot.count,!g_garage_manual,r,resume);
            if(!r&&!resume){enabled=1;notify("Garage: enabled, %u/40 stored vehicles",snapshot.count);}
            else {g_garage_manual=0;if(!g_garage_noted)notify("Garage: could not enable (%d); see payload.log",r);g_garage_noted=1;}
        }
    }
    char title[160];
    if(!ready||g_garage_stable<1)snprintf(title,sizeof title,"Stored vehicles: checking save...");
    else if(enabled)snprintf(title,sizeof title,"Stored vehicles: %u/40",snapshot.count);
    else if(want)snprintf(title,sizeof title,"Stored vehicles: %u (activation pending)",snapshot.count);
    else snprintf(title,sizeof title,"Enable expanded registration (%u/12)",snapshot.count);
    int interactive=ready&&g_garage_stable>=1&&!enabled&&!want;
    if(g_garage_menu&&paused&&(strcmp(title,g_garage_title)||request!=(uint32_t)enabled)){
        if(!garage_stop()){
            int r=garage_row_stopped(&ui,title,enabled,interactive),resume=kill(g_pid,SIGCONT);
            if(!r&&!resume)snprintf(g_garage_title,sizeof g_garage_title,"%s",title);
        }
    }
}
#endif
