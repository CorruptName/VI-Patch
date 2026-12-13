/* Local opt-in receipts. Game save images are opened READ ONLY. A receipt is
 * valid only for the exact account, slot and SHA-256 contents. Manual slots
 * use the disk image; slot 15 uses the successful save-memory API buffer. */
#ifndef VIP_GARAGE_SAVEDATA_H
#define VIP_GARAGE_SAVEDATA_H
#include "garage_sha256.h"
#include "garage_receipt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#define GD_DIR "/data/vi-patch/garage-saves"
static void gd_path(char *p,size_t n,uint32_t user,unsigned slot){
    snprintf(p,n,"/user/home/%08x/savedata_prospero/PPSA38500/sdimg_SAVEDATASARC%04u",user,slot);
}
static int gd_absent(uint32_t user,unsigned slot){
    if(!gd_key(user,slot)||slot==15)return 0;
    char path[192];struct stat st;gd_path(path,sizeof path,user,slot);
    return stat(path,&st)<0&&errno==ENOENT;
}
static int gd_hash(uint32_t user,unsigned slot,struct gd_image *out){
    if(!gd_key(user,slot)||slot==15)return -1;
    char path[192];gd_path(path,sizeof path,user,slot);
    FILE *f=fopen(path,"rb");if(!f)return -1;
    struct stat before,after;int r=-1;
    uint8_t *buffer=malloc(65536);struct gh_sha256 hash;gh_init(&hash);
    if(!buffer||fstat(fileno(f),&before)||!S_ISREG(before.st_mode)||before.st_size<4096||before.st_size>64*1024*1024)goto done;
    size_t n;while((n=fread(buffer,1,65536,f)))gh_update(&hash,buffer,n);
    if(ferror(f)||fstat(fileno(f),&after)||before.st_size!=after.st_size||
       before.st_mtime!=after.st_mtime||before.st_ctime!=after.st_ctime||hash.bytes!=(uint64_t)before.st_size)goto done;
    out->size=hash.bytes;gh_final(&hash,out->hash);r=0;
done:
    free(buffer);fclose(f);return r;
}
static void gd_receipt_path(char *p,size_t n,uint32_t user,unsigned slot){snprintf(p,n,GD_DIR "/%08x-%04u.bin",user,slot);}
static int gd_lookup_image(uint32_t user,unsigned slot,const struct gd_image *image){
    if(!gd_key(user,slot))return 0;
    char path[160];gd_receipt_path(path,sizeof path,user,slot);FILE *f=fopen(path,"rb");if(!f)return 0;
    uint8_t b[56];int valid=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF&&!ferror(f);fclose(f);
    return valid&&gd_matches(b,user,slot,image);
}
static int gd_clear(uint32_t user,unsigned slot){
    if(!gd_key(user,slot))return -1;
    char path[160];gd_receipt_path(path,sizeof path,user,slot);
    return !unlink(path)||errno==ENOENT?0:-1;
}
static int gd_lookup(uint32_t user,unsigned slot){
    if(!gd_key(user,slot)||slot==15)return 0;
    char path[160];gd_receipt_path(path,sizeof path,user,slot);FILE *f=fopen(path,"rb");if(!f)return 0;
    uint8_t b[56];int valid=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF&&!ferror(f);fclose(f);
    if(!valid)return 0;
    struct gd_image image={0};return !gd_hash(user,slot,&image)&&gd_matches(b,user,slot,&image);
}
static int gd_store(uint32_t user,unsigned slot,const struct gd_image *im){
    if(!gd_key(user,slot))return -1;
    char path[160],temp[180];gd_receipt_path(path,sizeof path,user,slot);snprintf(temp,sizeof temp,"%s.tmp",path);
    mkdir(GD_DIR,0700);uint8_t b[56];gd_encode(b,user,slot,im);
    FILE *f=fopen(temp,"wb");if(!f)return -1;
    int r=fwrite(b,1,sizeof b,f)!=sizeof b||fflush(f)||fsync(fileno(f));
    if(fclose(f))r=1;
    if(!r&&rename(temp,path))r=1;
    if(r)unlink(temp);
    return r?-1:0;
}
#endif
