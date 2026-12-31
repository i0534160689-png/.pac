#include "map_data.h"
static uint32_t be(const uint8_t *s,unsigned n){uint32_t x=0;while(n--)x=(x<<8)|*s++;return x;}
static uint32_t le(const uint8_t *s,unsigned n){uint32_t x=0;while(n)x=(x<<8)|s[--n];return x;}
static int rd(const map_source *s,uint32_t at,uint8_t *b,size_t n){
    if(!s||!s->read||at>s->size||n>s->size-at)return MAP_INVALID;
    return s->read(s->ctx,at,b,n)==0?MAP_OK:MAP_IO;
}
int map_open_section(const map_source *s,uint8_t id,map_section *out){
    uint8_t h[8],x[9],seen[32]={0};uint32_t prev;map_section found={0,0};int e,hit=0;
    if(!out||(e=rd(s,0,h,8)))return out?e:MAP_INVALID;
    if(h[0]!='I'||h[1]!='L'||!((h[2]=='M'&&h[3]=='P')||(h[2]=='B'&&h[3]=='S'))||be(h+4,2)!=1)return MAP_INVALID;
    unsigned n=be(h+6,2);
    if(!n||n>256)return MAP_INVALID;
    prev=8+9*n;if(prev>s->size)return MAP_INVALID;
    for(unsigned i=0;i<n;i++){
        if((e=rd(s,8+9*i,x,9)))return e;
        unsigned k=x[0];if(seen[k/8]&(1u<<(k%8)))return MAP_INVALID;
        seen[k/8]|=(uint8_t)(1u<<(k%8));
        uint32_t off=be(x+1,4),size=be(x+5,4);
        if(off!=prev||off>s->size||size>s->size-off)return MAP_INVALID;
        prev=off+size;
        if(k==id){found.offset=off;found.size=size;hit=1;}
    }
    if(prev!=s->size)return MAP_INVALID;
    if(!hit)return MAP_NOT_FOUND;
    *out=found;return MAP_OK;
}
int map_cell_estimate(const map_source *s,uint16_t mcc,uint16_t mnc,uint32_t area,cell_estimate *out){
    uint8_t h[64],r[20];int e;
    if(!out)return MAP_INVALID;
    if((e=rd(s,0,h,sizeof h)))return e;
    if(h[0]!='U'||h[1]!='C'||h[2]!='L'||h[3]!='1')return MAP_INVALID;
    uint32_t n=le(h+12,4),off=le(h+16,4),groups=le(h+4,4),directory=le(h+8,4),start=le(h+24,4),end=le(h+28,4);
    if(directory!=64||groups>(s->size-directory)/16||directory+groups*16!=start||start>off||end!=off||off>s->size||n>(s->size-off)/20||off+n*20!=s->size)return MAP_INVALID;
    uint32_t low=0,high=n;
    while(low<high){
        uint32_t mid=low+(high-low)/2;
        if((e=rd(s,off+mid*20,r,20)))return e;
        uint32_t a=le(r,2),b=le(r+2,2),c=le(r+4,4);
        if(a<mcc||(a==mcc&&(b<mnc||(b==mnc&&c<area))))low=mid+1;
        else high=mid;
    }
    if(low==n)return MAP_NOT_FOUND;
    if((e=rd(s,off+low*20,r,20)))return e;
    if(le(r,2)!=mcc||le(r+2,2)!=mnc||le(r+4,4)!=area)return MAP_NOT_FOUND;
    uint32_t lat=le(r+8,4),lon=le(r+12,4);
    /* This supplied Israeli dataset only contains positive lat/lon. */
    if(lat<29000000||lat>34000000||lon<34000000||lon>36000000)return MAP_INVALID;
    out->lat_e6=(int32_t)lat;out->lon_e6=(int32_t)lon;out->raw_quality=le(r+16,4);return MAP_OK;
}
