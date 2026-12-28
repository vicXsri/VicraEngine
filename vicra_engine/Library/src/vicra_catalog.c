/* Platform adapter: bounded package discovery, one folder level below Games. */
#include "vicra_catalog.h"
#include "vicra_reader.h"
#include "audio_player.h"
#include "fatfs.h"
#include "scb.h"
#include <stdio.h>
#include <string.h>

static vicra_package_t packages[VICRA_CATALOG_MAX];
static unsigned game_count;
static lv_image_dsc_t package_images[VICRA_CATALOG_MAX];
static const lv_image_dsc_t *game_images[VICRA_CATALOG_MAX];
static uint8_t package_icon_pixels[VICRA_CATALOG_MAX][40*40*4] VICRA_BULK_RAM;
static void catalog_file(const char *path)
{
    if(game_count>=VICRA_CATALOG_MAX)return;
    FIL f; UINT got=0; vicra_package_t candidate;
    if(!vicra_catalog_read(path,&candidate)){
        printf("Rejected VICRA package: %s\n",path);
        return;
    }
    bool ok;
    for(unsigned i=0;i<game_count;++i)if(!strcmp(packages[i].id,candidate.id))return;
    unsigned n=game_count++;packages[n]=candidate;game_images[n]=NULL;
    if(f_open(&f,candidate.icon,FA_READ)==FR_OK){
        ok=f_size(&f)==sizeof(package_icon_pixels[n]) && f_read(&f,package_icon_pixels[n],sizeof(package_icon_pixels[n]),&got)==FR_OK && got==sizeof(package_icon_pixels[n]);
        f_close(&f);if(ok){
            lv_image_dsc_t *im=&package_images[n];memset(im,0,sizeof(*im));im->header.magic=LV_IMAGE_HEADER_MAGIC;
            im->header.cf=LV_COLOR_FORMAT_ARGB8888;im->header.w=im->header.h=40;im->header.stride=160;
            im->data=package_icon_pixels[n];im->data_size=sizeof(package_icon_pixels[n]);
            SCB_D_CACHE_CLEAN_BY_ADDR((uint32_t)im->data,im->data_size);game_images[n]=im;
        }
    }
    audio_process();
}
static struct {char path[256];bool descend;} catalog_directories[VICRA_CATALOG_MAX*2+2];
static char catalog_files[VICRA_CATALOG_MAX][256];
static unsigned catalog_directory_count;
static bool catalog_extension(const char *name)
{
    size_t n=strlen(name);if(n<=6)return false;
    const char *suffix=".vicra";name+=n-6;
    for(unsigned i=0;i<6;++i){char c=name[i];if(c>='A' && c<='Z')c+='a'-'A';if(c!=suffix[i])return false;}
    return true;
}
static void catalog_folder(const char *folder,bool descend)
{
    DIR dir;FILINFO info;if(f_opendir(&dir,folder)!=FR_OK)return;
    unsigned files=0;
    while(game_count<VICRA_CATALOG_MAX && f_readdir(&dir,&info)==FR_OK && info.fname[0]){
        if(info.fname[0]=='.')continue;
        char path[256];
        int len=snprintf(path,sizeof(path),"%s/%s",folder,info.fname);if(len<0 || len>=(int)sizeof(path))continue;
        if(info.fattrib&AM_DIR){
            if(descend && catalog_directory_count<VICRA_CATALOG_MAX*2+2){
                strcpy(catalog_directories[catalog_directory_count].path,path);
                catalog_directories[catalog_directory_count++].descend=false;
            }
        }
        else if(files<VICRA_CATALOG_MAX && catalog_extension(info.fname))strcpy(catalog_files[files++],path);
        audio_process();
    }f_closedir(&dir);
    /* FatFs has only two locks: audio may own one. Release the directory
       before opening a manifest, an icon, or another directory. */
    for(unsigned i=0;i<files;++i)catalog_file(catalog_files[i]);
}
void vicra_catalog_scan(void)
{
    game_count=0;memset(game_images,0,sizeof(game_images));
    catalog_directory_count=2;
    strcpy(catalog_directories[0].path,"0:/Games");catalog_directories[0].descend=true;
    strcpy(catalog_directories[1].path,"0:/Assets/Games");catalog_directories[1].descend=true;
    for(unsigned i=0;i<catalog_directory_count && game_count<VICRA_CATALOG_MAX;++i)
        catalog_folder(catalog_directories[i].path,catalog_directories[i].descend);
}
unsigned vicra_catalog_count(void){return game_count;}
const vicra_package_t *vicra_catalog_package(unsigned index){return &packages[index];}
const lv_image_dsc_t *vicra_catalog_icon(unsigned index){return game_images[index];}
