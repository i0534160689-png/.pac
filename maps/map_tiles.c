#include "map_tiles.h"
static uint32_t be(const uint8_t *p,unsigned n){uint32_t v=0;while(n--)v=v*256+*p++;return v;}
static int rd(const map_tile_grid *g,uint32_t off,uint8_t *p,size_t n){
    if(!g||!g->source||!g->source->read||off>g->section.size||n>g->section.size-off||g->section.offset>g->source->size||g->section.size>g->source->size-g->section.offset)return MAP_INVALID;
    return g->source->read(g->source->ctx,g->section.offset+off,p,n)==0?MAP_OK:MAP_IO;
}
int map_grid_open(const map_source *s,uint8_t id,map_tile_grid *out){
    map_tile_grid g={0};uint8_t h[17];int e;
    if(!out)return MAP_INVALID;
    g.source=s;if((e=map_open_section(s,id,&g.section)))return e;
    if((e=rd(&g,0,h,sizeof h)))return e;
    g.lat_e6=be(h,4);g.lon_e6=be(h+4,4);g.step_e6=be(h+8,4);
    g.nx=(uint16_t)be(h+12,2);g.ny=(uint16_t)be(h+14,2);g.type=h[16];
    if(!g.step_e6||!g.nx||!g.ny||g.lat_e6>90000000||g.lon_e6>180000000||g.ny>(g.section.size-17)/6)return MAP_INVALID;
    *out=g;return MAP_OK;
}
int map_grid_locate(const map_tile_grid *g,int32_t lat,int32_t lon,uint16_t *x,uint16_t *y){
    uint32_t xx,yy;
    if(!g||!g->step_e6||!x||!y)return MAP_INVALID;
    if(lat<0||lon<0||(uint32_t)lat<g->lat_e6||(uint32_t)lon<g->lon_e6)return MAP_NOT_FOUND;
    xx=((uint32_t)lon-g->lon_e6)/g->step_e6;yy=((uint32_t)lat-g->lat_e6)/g->step_e6;
    if(xx>=g->nx||yy>=g->ny)return MAP_NOT_FOUND;
    *x=(uint16_t)xx;*y=(uint16_t)yy;return MAP_OK;
}
int map_grid_tile(const map_tile_grid *g,uint16_t x,uint16_t y,map_section *out){
    uint8_t row[6],r[10];uint32_t off,n,lo=0,hi,at,len;int e;
    if(!g||!out)return MAP_INVALID;
    if(x>=g->nx||y>=g->ny)return MAP_NOT_FOUND;
    if((e=rd(g,17+6u*y,row,sizeof row)))return e;
    off=be(row,4);n=be(row+4,2);
    if(!n)return MAP_NOT_FOUND;
    if(off<17+6u*g->ny||off>g->section.size||n>g->nx||n>(g->section.size-off)/10)return MAP_INVALID;
    hi=n;
    while(lo<hi){uint32_t mid=lo+(hi-lo)/2;
        if((e=rd(g,off+10*mid,r,sizeof r)))return e;
        if(be(r,2)<x)lo=mid+1;else hi=mid;
    }
    if(lo==n)return MAP_NOT_FOUND;
    if((e=rd(g,off+10*lo,r,sizeof r)))return e;
    if(be(r,2)!=x)return MAP_NOT_FOUND;
    at=be(r+2,4);len=be(r+6,4);
    if(at<off+10*n||at>g->section.size||!len||len>g->section.size-at)return MAP_INVALID;
    out->offset=g->section.offset+at;out->size=len;return MAP_OK;
}
