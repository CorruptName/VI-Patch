/* Included after VI-Patch's memory, pad and own-block helpers. */
#ifndef VIP_GARAGE_RUNTIME_H
#define VIP_GARAGE_RUNTIME_H
#include "garage_count.h"
#include "garage_shop.h"
#include "garage_menu.h"
#include "garage_load.h"
#include "garage_activation.h"
#include "garage_savedata.h"
#include "garage_autosave.h"
static uint64_t g_garage_manager;
static pid_t g_garage_pid;
static struct gn_snapshot g_garage_last;
static unsigned g_garage_stable;
static int g_garage_menu,g_garage_noted,g_garage_hook,g_garage_checked;
static int g_garage_autohook;
static uint64_t g_garage_autosaved;
static struct ga_state g_garage_activation;
static struct gl_event g_garage_event;
static struct {int tracking,eligible,baseline,phase;uint32_t user;unsigned slot;uint64_t sequence;int64_t due;struct gd_image before,after;} g_garage_save;
static int64_t g_garage_scan_at;
static char g_garage_title[160];
static int garage_phys_read(void *ctx,uint64_t a,void *p,size_t n){(void)ctx;return phys_rw(a,p,n,0);}
static int garage_phys_write(void *ctx,uint64_t a,const void *p,size_t n){(void)ctx;return phys_rw(a,(void *)p,n,1);}
static int garage_pause(void){uint8_t p=0;return !rc_rd(g_base+RVA_TIMEFLAGS+1,&p,1)&&p;}
static int garage_stop(int require_pause){
    if(find_gta()!=g_pid||gc_process_state()<0||gc_process_state()==4||(require_pause&&!garage_pause()))return -1;
    if(kill(g_pid,SIGSTOP))return -1;
    for(unsigned i=0;i<50;i++){if(gc_process_state()==4){if(!require_pause||garage_pause())return 0;kill(g_pid,SIGCONT);return -1;}usleep(2000);}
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
    if(gm_checked_write(m,m->base+GM_TITLE_BUF,text,sizeof text))return GC_WRITE_ERROR;
    return gm_row_state_stopped(m,enabled,interactive);
}
/* This fast observer records a manual save only when active at its start and
 * still in the same loaded world at completion. An aborted/ambiguous write is
 * never an opt-in. Exact image receipts also reject later unmodded overwrites. */
static void garage_autosave_fast(void){
    if(!g_game||!g_garage_autohook||g_garage_pid!=g_pid)return;
    struct gc_memory m={0,gc_read_game,gc_write_game,g_base};struct am_snapshot save={0};struct gl_event current={0};
    if(am_read(&m,1,&save)||save.sequence==g_garage_autosaved||gl_read(&m,&current))return;
    /* A save can happen before script activation settles after loading. Wait
     * for that world's opt-in decision instead of clearing its receipt early. */
    int settled=g_garage_checked&&g_garage_activation.valid;
    int opted=am_save_choice(&save,current.sequence,g_garage_event.sequence,settled,g_garage_activation.manual);
    if(opted<0)return;
    struct gd_image image={save.size,{0}};gm_copy(image.hash,save.hash,32);
    int r=opted?gd_store(save.user,15,&image):gd_clear(save.user,15);
    lg("Garage autosave receipt: event=%llu generation=%llu opted=%d result=%d",(unsigned long long)save.sequence,(unsigned long long)save.generation,opted,r);
    if(!r)g_garage_autosaved=save.sequence;
}
static void garage_save_fast(void){
    if(!g_game||!g_garage_hook||g_garage_pid!=g_pid)return;
    garage_autosave_fast();
    struct gc_memory m={0,gc_read_game,gc_write_game,g_base};struct gl_event event={0};
    uint32_t kind=0,user=0;unsigned slot=0;uint8_t pending=0;
    if(gl_read(&m,&event)||gl_operation(&m,&kind,&pending,&user,&slot))return;
    if(pending||kind==3||event.sequence!=g_garage_event.sequence){
        ga_loading(&g_garage_activation);g_garage_checked=0;g_garage_stable=0;
        g_garage_save.tracking=0;return;
    }
    if(kind==5&&slot<15){
        if(!g_garage_save.tracking||g_garage_save.user!=user||g_garage_save.slot!=slot){
            memset(&g_garage_save,0,sizeof g_garage_save);
            g_garage_save.tracking=1;g_garage_save.user=user;g_garage_save.slot=slot;
            g_garage_save.sequence=event.sequence;
            g_garage_save.eligible=event.active&&g_garage_activation.valid&&g_garage_activation.manual;
            if(g_garage_save.eligible){
                int absent=gd_absent(user,slot);
                g_garage_save.baseline=!gd_hash(user,slot,&g_garage_save.before);
                if(!g_garage_save.baseline&&!absent)g_garage_save.eligible=0;
                lg("Garage receipt: observing manual save user=%08x slot=%u",user,slot);
            }
        }
        g_garage_save.phase=0;g_garage_save.due=now_ms()+1500;return;
    }
    if(!g_garage_save.tracking)return;
    if(!g_garage_save.eligible||event.sequence!=g_garage_save.sequence){g_garage_save.tracking=0;return;}
    if(kind||now_ms()<g_garage_save.due)return;
    struct gd_image image={0};
    if(gd_hash(g_garage_save.user,g_garage_save.slot,&image)){
        lg("Garage receipt: image unavailable; opt-in not persisted");g_garage_save.tracking=0;return;
    }
    if(!g_garage_save.phase){
        g_garage_save.after=image;g_garage_save.phase=1;g_garage_save.due=now_ms()+1500;return;
    }
    struct gl_event check={0};uint32_t k2=0,u2=0;unsigned s2=0;uint8_t p2=0;
    int stable=gd_equal(&image,&g_garage_save.after)&&
        (!g_garage_save.baseline||!gd_equal(&image,&g_garage_save.before))&&
        !gl_read(&m,&check)&&check.sequence==event.sequence&&check.active&&
        !gl_operation(&m,&k2,&p2,&u2,&s2)&&!k2&&!p2;
    int r=stable?gd_store(g_garage_save.user,g_garage_save.slot,&image):-1;
    lg("Garage receipt: user=%08x slot=%u stable=%d result=%d",g_garage_save.user,g_garage_save.slot,stable,r);
    if(!r)notify("Garage: opt-in remembered for manual save %u",g_garage_save.slot);
    else notify("Garage: opt-in not remembered; save manually again");
    g_garage_save.tracking=0;
}
static int garage_idle_same(const struct gc_memory *m,uint64_t sequence){
    uint32_t kind=0;uint8_t pending=0;struct gl_event e={0};
    return !gl_read(m,&e)&&e.sequence==sequence&&!gl_activity(m,&kind,&pending)&&!pending&&!kind;
}
static void garage_auto_addresses(uint64_t *get,uint64_t *set){
    uint32_t handle=0;*get=*set=0;
    if(!kernel_dynlib_handle(g_pid,"libSceSaveData.native.sprx",&handle)){
        *get=kernel_dynlib_dlsym(g_pid,handle,"sceSaveDataGetSaveDataMemory2");
        *set=kernel_dynlib_dlsym(g_pid,handle,"sceSaveDataSetSaveDataMemory2");
    }
}
/* Called while the original payload is still waiting for its patch groups.
 * Startup observation must not wait for the controller/menu allocation. */
static int garage_bootstrap(void){
    uint64_t get=0,set=0;garage_auto_addresses(&get,&set);
    if(!get||!set)return 0;
    struct gc_memory ui={0,garage_phys_read,garage_phys_write,g_base};
    if(garage_stop(0))return 0;
    int load=gl_install_stopped(&ui),automatic=GC_NOT_LOADED;
    if(!load)automatic=am_install_stopped(&ui,get,set);
    int resume=kill(g_pid,SIGCONT);
    if(!load&&!automatic&&!resume){lg("Garage startup observers: installed before patch-group initialization");return 1;}
    return 0;
}
static void garage_tick(void){
    if(!g_game)return;
    if(g_garage_pid!=g_pid){
        g_garage_pid=g_pid;g_garage_manager=0;g_garage_scan_at=0;g_garage_stable=0;
        g_garage_menu=g_garage_noted=g_garage_hook=g_garage_checked=0;
        g_garage_autohook=0;g_garage_autosaved=0;
        memset(&g_garage_activation,0,sizeof g_garage_activation);memset(&g_garage_event,0,sizeof g_garage_event);
        memset(&g_garage_save,0,sizeof g_garage_save);
        memset(&g_garage_last,0,sizeof g_garage_last);g_garage_title[0]=0;
    }
    struct gc_memory m={0,gc_read_game,gc_write_game,g_base},ui={0,garage_phys_read,garage_phys_write,g_base};
    uint32_t kind=0;uint8_t pending=0;
    if(gl_activity(&m,&kind,&pending))return;
    if(!g_garage_hook&&!kind&&!pending){
        uint64_t get=0,set=0;garage_auto_addresses(&get,&set);
        if(!garage_stop(0)){
            int r=gl_activity(&m,&kind,&pending),automatic=GC_NOT_LOADED;
            if(!r&&!kind&&!pending)r=gl_install_stopped(&ui);else r=GC_NOT_LOADED;
            /* Publish both observers before the first load can begin. */
            if(!r&&get&&set)automatic=am_install_stopped(&ui,get,set);
            int resume=kill(g_pid,SIGCONT);lg("Garage load observer: install=%d resume=%d",r,resume);
            if(!r&&!resume)g_garage_hook=1;
            lg("Garage autosave observer: install=%d resume=%d",automatic,resume);
            if(!automatic&&!resume)g_garage_autohook=1;
        }
    }
    if(!g_garage_hook)return;
    if(!g_garage_autohook&&!kind&&!pending){
        uint64_t get=0,set=0;garage_auto_addresses(&get,&set);
        if(get&&set&&!garage_stop(0)){
            int r=gl_activity(&m,&kind,&pending);
            if(!r&&!kind&&!pending)r=am_install_stopped(&ui,get,set);else r=GC_NOT_LOADED;
            int resume=kill(g_pid,SIGCONT);lg("Garage autosave observer: install=%d resume=%d",r,resume);
            if(!r&&!resume)g_garage_autohook=1;
        }
    }
    garage_autosave_fast();
    struct gl_event event={0};if(gl_read(&m,&event))return;
    if(event.sequence!=g_garage_event.sequence){
        lg("Garage load: sequence=%llu account=%08x slot=%u",(unsigned long long)event.sequence,event.user,event.slot);
        ga_loading(&g_garage_activation);g_garage_checked=0;g_garage_stable=0;g_garage_title[0]=0;
        g_garage_save.tracking=0;
    }
    g_garage_event=event;
    if(pending||kind==3){ga_loading(&g_garage_activation);g_garage_checked=0;g_garage_stable=0;return;}
    if(kind)return;
    struct gc_target story={0};struct gr_target reg={0};struct gp_target phone={0};struct gs_target shop={0};
    struct gn_snapshot snapshot={0};
    int ready=!gc_find(&m,&story)&&!gr_find(&m,&reg)&&!gp_find(&m,&phone)&&!gs_find(&m,&shop)&&
        !garage_snapshot(&m,&story,&snapshot);
    if(ready){
        struct ga_key key={event.sequence,story.program,reg.program,phone.program};
        if(ga_observe(&g_garage_activation,&key)){g_garage_checked=0;g_garage_stable=0;g_garage_title[0]=0;}
        if(garage_same_load(&snapshot,&g_garage_last)&&snapshot.count==g_garage_last.count&&snapshot.fingerprint==g_garage_last.fingerprint){if(g_garage_stable<3)g_garage_stable++;}
        else g_garage_stable=0;
        g_garage_last=snapshot;
    }else {g_garage_stable=0;g_garage_activation.armed=0;}
    int stable=ready&&g_garage_stable>=2,paused=garage_pause();
    if(stable&&(!g_garage_checked||(!g_garage_activation.manual&&event.slot==15))){
        int first_check=!g_garage_checked;
        int receipt=0;
        if(event.sequence&&event.slot==15&&g_garage_autohook){
            struct am_snapshot loaded={0};
            if(!am_read(&m,0,&loaded)&&loaded.generation==event.sequence&&loaded.user==event.user){
                struct gd_image image={loaded.size,{0}};gm_copy(image.hash,loaded.hash,32);
                receipt=gd_lookup_image(event.user,15,&image);
            }
        }else if(event.sequence)receipt=gd_lookup(event.user,event.slot);
        if(snapshot.count>12||receipt||event.active)g_garage_activation.manual=1;
        g_garage_checked=1;
        if(first_check||receipt)lg("Garage policy: count=%u receipt=%d retained=%d want=%d",snapshot.count,receipt,event.active,ga_want(&g_garage_activation,snapshot.count));
    }
    if(!g_garage_menu&&g_own&&vireq_here()&&paused){
        if(!garage_stop(1)){
            int r=gm_install_stopped(&ui);if(!r)r=gm_lock_install_stopped(&ui);
            int resume=kill(g_pid,SIGCONT);lg("Garage menu: install=%d resume=%d",r,resume);
            if(!r&&!resume)g_garage_menu=1;
            else {if(!g_garage_noted)notify("Garage menu unavailable (%d)",r);g_garage_noted=1;return;}
        }
    }
    int enabled=ready&&reg.on&&phone.on&&shop.on&&!story.on;
    uint32_t request=0;
    if(g_garage_menu&&paused)rc_rd(g_base+GM_VALUE,&request,4);
    if(g_garage_menu&&ga_request(&g_garage_activation,stable,paused,enabled,snapshot.count,request))
        lg("Garage: explicit Enable selected for load %llu",(unsigned long long)event.sequence);
    int want=stable&&ga_want(&g_garage_activation,snapshot.count);
    if(want)g_garage_activation.manual=1;
    int dirty=ready&&(reg.on||phone.on||shop.on||story.on);
    if(stable&&((want&&!enabled)||(!want&&dirty)||event.active!=want)){
        if(!garage_stop(0)){
            struct gn_snapshot now={0};int r=GC_NOT_LOADED;
            if(garage_idle_same(&m,event.sequence)){
                r=gn_read(&m,snapshot.manager,story.program+0x475658u,&now);
                if(!r&&garage_same_load(&now,&snapshot)&&now.count==snapshot.count&&now.fingerprint==snapshot.fingerprint)
                    r=garage_full_set_stopped(&m,want,&story,&reg,&phone,&shop);
                else if(!r)r=GC_READ_ERROR;
                if(!r){uint32_t active=(uint32_t)want;r=gm_checked_write(&ui,g_base+GL_ACTIVE,&active,4);}
            }
            int resume=kill(g_pid,SIGCONT);
            lg("Garage: apply want=%d count=%u sequence=%llu result=%d resume=%d",want,snapshot.count,(unsigned long long)event.sequence,r,resume);
            if(!r&&!resume){enabled=want;g_garage_event.active=want;if(want)notify("Garage: enabled, %u/40 stored vehicles",snapshot.count);}
            else {if(!g_garage_noted)notify("Garage: activation incomplete (%d); see payload.log",r);g_garage_noted=1;}
        }
    }
    char title[160];
    if(!stable)snprintf(title,sizeof title,"Stored vehicles: checking save...");
    else if(enabled)snprintf(title,sizeof title,"Stored vehicles: %u/40",snapshot.count);
    else if(want)snprintf(title,sizeof title,"Stored vehicles: %u (activation pending)",snapshot.count);
    else snprintf(title,sizeof title,"Enable expanded registration (%u/12)",snapshot.count);
    int interactive=stable&&!enabled&&!want;
    if(g_garage_menu&&paused&&(strcmp(title,g_garage_title)||request!=(uint32_t)enabled||(!g_garage_activation.armed&&interactive))){
        if(!garage_stop(1)){
            int r=garage_idle_same(&m,event.sequence)?garage_row_stopped(&ui,title,enabled,interactive):GC_NOT_LOADED;
            int resume=kill(g_pid,SIGCONT);
            if(!r&&!resume){snprintf(g_garage_title,sizeof g_garage_title,"%s",title);g_garage_activation.armed=interactive;}
        }
    }
}
#endif
