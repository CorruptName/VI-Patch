/* Activation belongs to one loaded world and its script instances. A displayed
 * On value from another world is never an Enable request. No save files edited. */
#ifndef VIP_GARAGE_ACTIVATION_H
#define VIP_GARAGE_ACTIVATION_H
#include "garage_capacity.h"
struct ga_key {uint64_t generation,story,shared,phone;};
struct ga_state {struct ga_key key;int valid,manual,armed;};
static int ga_same(const struct ga_key *a,const struct ga_key *b){
    return a->generation==b->generation&&a->story==b->story&&a->shared==b->shared&&a->phone==b->phone;
}
static void ga_loading(struct ga_state *s){s->valid=s->manual=s->armed=0;}
static int ga_observe(struct ga_state *s,const struct ga_key *key){
    if(s->valid&&ga_same(&s->key,key))return 0;
    s->key=*key;s->valid=1;s->manual=s->armed=0;return 1;
}
static int ga_want(const struct ga_state *s,unsigned count){return s->valid&&(count>12||s->manual);}
static int ga_request(struct ga_state *s,int stable,int paused,int enabled,unsigned count,uint32_t value){
    if(!s->valid||!s->armed||!stable||!paused||enabled||count>12||!value)return 0;
    s->manual=1;s->armed=0;return 1;
}
#endif
