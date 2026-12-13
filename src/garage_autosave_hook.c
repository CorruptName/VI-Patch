/* Read-only observation of full autosave buffers at the SaveDataMemory2 API.
 * Forward the request unchanged; publish a digest only after API success. */
#include <stdint.h>
#include <stddef.h>
#include "garage_sha256.h"
struct am_descriptor {const uint8_t *bytes;uint64_t size,offset;};
struct am_request {uint32_t user,pad;const struct am_descriptor *data;};
struct am_event {uint64_t sequence,generation,size;uint32_t user,active;uint8_t hash[32];};
struct am_owned {uint32_t magic,size;int (*get)(const struct am_request *);int (*set)(const struct am_request *);uint64_t reserved;struct am_event loaded,saved;};
extern __attribute__((visibility("hidden"))) volatile struct am_owned am_data;
extern __attribute__((visibility("hidden"))) volatile uint64_t am_generation,am_filename;
extern __attribute__((visibility("hidden"))) volatile uint32_t am_active,am_operation;
static int am_observe(const struct am_request *request,int saving){
    uint64_t generation=am_generation;uint32_t active=am_active,kind=am_operation;
    int result=saving?am_data.set(request):am_data.get(request);
    if(result||kind!=(saving?6u:3u)||am_operation!=kind||am_generation!=generation||
       (generation&1)||!generation||am_filename!=0x3531303043524153ULL||active>1||
       !request||!request->user||request->user>=0x80000000u||!request->data)return result;
    const struct am_descriptor *d=request->data;
    if(!d->bytes||d->offset||d->size<=0x170||d->size>0x200000)return result;
    struct gh_sha256 hash;uint8_t digest[32];gh_init(&hash);gh_update(&hash,d->bytes,(size_t)d->size);gh_final(&hash,digest);
    if(am_generation!=generation||am_operation!=kind)return result;
    volatile struct am_event *event=saving?&am_data.saved:&am_data.loaded;
    event->sequence++;event->generation=generation;event->size=d->size;
    event->user=request->user;event->active=active;
    for(unsigned i=0;i<32;i++)event->hash[i]=digest[i];
    event->sequence++;return result;
}
__attribute__((section(".entry_get"))) int am_get(const struct am_request *p){return am_observe(p,0);}
__attribute__((section(".entry_set"))) int am_set(const struct am_request *p){return am_observe(p,1);}
