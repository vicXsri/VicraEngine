#ifndef VICRA_PACKAGE_H
#define VICRA_PACKAGE_H
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stddef.h>

typedef struct {
    char id[32], title[32], runtime[32], type[12];
    char icon[192], logic[192], wallpaper[192], save_directory[192];
    const uint8_t *cached_image;
    uint32_t image_bytes, memory_bytes;
} vicra_package_t;


static inline bool vicra_path(const char *path)
{
    return !strncmp(path,"0:/",3) && path[3] && !strstr(path,"..") &&
           !strchr(path,'\\') && !strchr(path+2,':') && !strstr(path,"//");
}
static inline void vicra_space(const char **p,const char *end)
{
    while(*p<end && strchr(" \t\r\n",**p)) ++*p;
}
static inline bool vicra_string(const char **p,const char *end,char *out,size_t cap)
{
    if(*p>=end || *(*p)++!='"')return false;
    size_t n=0;
    while(*p<end){
        unsigned char c=*(*p)++;
        if(c=='"'){out[n]=0;return true;}
        if(c=='\\'){
            if(*p>=end)return false;
            c=*(*p)++;
            if(c!='\\' && c!='"' && c!='/')return false;
        }
        if(c<32 || n+1>=cap)return false;
        out[n++]=(char)c;
    }
    return false;
}
static inline bool vicra_package_parse(const char *text,size_t bytes,vicra_package_t *out)
{
    if(!text || !out || bytes>=4096 || memchr(text,0,bytes))return false;
    const char *p=text,*end=text+bytes;
    vicra_package_t result={0};
    unsigned seen=0;
    char format[16];
    struct field {const char *key;char *value;size_t cap;};
#define FIELD(k) {#k,result.k,sizeof(result.k)}
    const struct field fields[]={
        {"format",format,sizeof(format)},FIELD(id),FIELD(title),FIELD(runtime),
        FIELD(type),FIELD(icon),FIELD(logic),FIELD(wallpaper),FIELD(save_directory)
    };
#undef FIELD
    vicra_space(&p,end);
    if(p==end || *p++!='{')return false;
    for(;;){
        char key[48],value[256];
        vicra_space(&p,end);
        if(!vicra_string(&p,end,key,sizeof(key)))return false;
        vicra_space(&p,end);
        if(p==end || *p++!=':')return false;
        vicra_space(&p,end);
        if(!vicra_string(&p,end,value,sizeof(value)))return false;
        for(unsigned i=0;i<sizeof(fields)/sizeof(fields[0]);++i){
            if(strcmp(key,fields[i].key))continue;
            if((seen&(1U<<i)) || !value[0] || strlen(value)>=fields[i].cap)return false;
            seen|=1U<<i;
            strcpy(fields[i].value,value);
        }
        vicra_space(&p,end);
        if(p==end)return false;
        if(*p=='}'){++p;break;}
        if(*p++!=',')return false;
    }
    vicra_space(&p,end);
    if(p!=end || (seen&127)!=127 || strcmp(format,"vicra-2") ||
       strcmp(result.runtime,"vicra-m7-v1") ||
       (strcmp(result.type,"arcade") && strcmp(result.type,"story")))return false;
    for(const char *s=result.id;*s;++s)
        if(!((*s>='a'&&*s<='z')||(*s>='0'&&*s<='9')||*s=='-'||*s=='_'))return false;
    if(!vicra_path(result.icon) || strcmp(result.logic,"embedded") ||
       (*result.wallpaper && !vicra_path(result.wallpaper)) ||
       (*result.save_directory && !vicra_path(result.save_directory)))return false;
    *out=result;
    return true;
}
#endif
