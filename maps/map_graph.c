#include "map_graph.h"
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
int map_graph_read_tile(const map_tile_grid *g,uint32_t tile,map_node_cb nc,map_edge_cb ec,void *ctx){
    map_section part;stream r={0};uint32_t strings,n,v,max_tiles;int e;
    if(!g||!g->source||!g->nx||!g->ny)return MAP_INVALID;
    max_tiles=(uint32_t)g->nx*g->ny;
    if(tile>=max_tiles)return MAP_NOT_FOUND;
    if((e=map_grid_tile(g,(uint16_t)(tile%g->nx),(uint16_t)(tile/g->nx),&part)))return e;
    r.s=g->source;r.start=part.offset;r.size=part.size;
    if((e=uv(&r,&strings)))return e;
    if(strings>r.size-r.pos)return MAP_INVALID;
    for(uint32_t i=0;i<strings;i++){
        if((e=uv(&r,&v)))return e;
        if(v>r.size-r.pos)return MAP_INVALID;
        r.pos+=v;
    }
    if((e=uv(&r,&n)))return e;
    if(n>(r.size-r.pos)/4)return MAP_INVALID;
    for(uint32_t i=0;i<n;i++){
        map_graph_node node={0};map_node_id id={tile,i};
        if((e=uv(&r,&node.x))||(e=uv(&r,&node.y))||(e=uv(&r,&node.flags)))return e;
        if(node.flags>1)return MAP_INVALID;
        if(node.flags&&( (e=uv(&r,&node.extra1))||(e=uv(&r,&node.extra2))))return e;
        if((e=uv(&r,&node.degree)))return e;
        if(node.degree>(r.size-r.pos)/6)return MAP_INVALID;
        if(nc&&(e=nc(ctx,id,&node)))return e;
        for(uint32_t j=0;j<node.degree;j++){
            map_graph_edge ed;
            if((e=uv(&r,&v)))return e;
            ed.target.tile=v?v-1:tile;
            if(ed.target.tile>=max_tiles)return MAP_INVALID;
            if((e=uv(&r,&ed.target.node))||(e=uv(&r,&ed.cost))||(e=uv(&r,&ed.attr))||(e=uv(&r,&ed.label))||(e=uv(&r,&ed.points)))return e;
            if(ed.label>strings||ed.points>(r.size-r.pos)/2)return MAP_INVALID;
            if(ed.target.tile==tile&&ed.target.node>=n)return MAP_INVALID;
            for(uint32_t p=0;p<ed.points;p++)if((e=uv(&r,&v))||(e=uv(&r,&v)))return e;
            if(ec&&(e=ec(ctx,id,&ed)))return e;
        }
    }
    return r.pos==r.size?MAP_OK:MAP_INVALID;
}
