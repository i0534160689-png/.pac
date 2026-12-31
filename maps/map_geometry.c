#include "map_geometry.h"
#include <limits.h>
typedef struct {const map_source *s;uint32_t start,size,pos,base;size_t n;uint8_t buf[256];} stream;
static int get(stream *r,uint8_t *v){
    if(r->pos>=r->size)return MAP_INVALID;
    if(r->pos<r->base||r->pos-r->base>=r->n){
        r->base=r->pos;r->n=r->size-r->pos;if(r->n>sizeof r->buf)r->n=sizeof r->buf;
        if(r->s->read(r->s->ctx,r->start+r->base,r->buf,r->n))return MAP_IO;
    }
    *v=r->buf[r->pos++-r->base];return MAP_OK;
}
static int uv(stream *r,uint32_t *v){
    uint8_t b;int e;*v=0;
    for(unsigned i=0;i<5;i++){
        if((e=get(r,&b)))return e;
        if(i==4&&b>15)return MAP_INVALID;
        *v|=(uint32_t)(b&127)<<(7*i);
        if(!(b&128))return MAP_OK;
    }
    return MAP_INVALID;
}
static int delta(uint32_t v,int32_t *p){
    int64_t d=(v&1)?-(int64_t)(v/2)-1:(int64_t)(v/2);
    d+=*p;if(d<INT32_MIN||d>INT32_MAX)return MAP_INVALID;*p=(int32_t)d;return MAP_OK;
}
int map_geometry_read(const map_source *s,const map_section *part,map_vertex_cb cb,void *ctx){
    stream r={0};uint32_t strings,n,len,k,l,f,np,v;int e;
    if(!part||!s||!s->read||part->offset>s->size||part->size>s->size-part->offset)return MAP_INVALID;
    r.s=s;r.start=part->offset;r.size=part->size;
    if((e=uv(&r,&strings)))return e;
    if(strings>r.size-r.pos)return MAP_INVALID;
    for(uint32_t i=0;i<strings;i++){
        if((e=uv(&r,&len)))return e;
        if(len>r.size-r.pos)return MAP_INVALID;
        r.pos+=len;
    }
    if((e=uv(&r,&n)))return e;
    if(n>(r.size-r.pos)/6)return MAP_INVALID;
    for(uint32_t i=0;i<n;i++){
        int32_t x=0,y=0;
        if((e=uv(&r,&k))||(e=uv(&r,&l))||(e=uv(&r,&f)))return e;
        if((f&1)&&(e=uv(&r,&v)))return e;
        if((f&2)&&(e=uv(&r,&v)))return e;
        if((e=uv(&r,&np)))return e;
        if(!np||np>(r.size-r.pos)/2)return MAP_INVALID;
        for(uint32_t j=0;j<np;j++){
            if((e=uv(&r,&v))||(e=delta(v,&x))||(e=uv(&r,&v))||(e=delta(v,&y)))return e;
            if(cb&&(e=cb(ctx,k,l,f,j,np,x,y)))return e;
        }
    }
    return r.pos==r.size?MAP_OK:MAP_INVALID;
}
