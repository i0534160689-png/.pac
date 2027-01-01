#include "nav_view.h"
#include "map_geometry.h"
#include <limits.h>
#define BG 0xf7be
#define MAP_LINE 0x8410
#define ROUTE 0x031f
#define CURSOR 0xf800
static int32_t clamp(int64_t v,int32_t a,int32_t b){return v<a?a:v>b?b:(int32_t)v;}
static int same(map_node_id a,map_node_id b){return a.tile==b.tile&&a.node==b.node;}
static nav_coord bounded(const nav_view *v,nav_coord p){
    const map_tile_grid *g=&v->graph;
    p.lat=clamp(p.lat,(int32_t)g->lat_e6,(int32_t)(g->lat_e6+(uint32_t)g->ny*g->step_e6-1));
    p.lon=clamp(p.lon,(int32_t)g->lon_e6,(int32_t)(g->lon_e6+(uint32_t)g->nx*g->step_e6-1));
    return p;
}
int nav_open(nav_view *v,const map_source *s,nav_coord start,map_route_workspace *w,map_node_id *p,uint32_t cap){
    int e;
    if(!v||!w||!p||!cap)return MAP_INVALID;
    *v=(nav_view){0};
    for(uint8_t i=0;i<4;i++)if((e=map_grid_open(s,i+1,&v->layers[i])))return e;
    if((e=map_grid_open(s,6,&v->graph)))return e;
    if((uint64_t)v->graph.lat_e6+(uint64_t)v->graph.ny*v->graph.step_e6>INT32_MAX||
       (uint64_t)v->graph.lon_e6+(uint64_t)v->graph.nx*v->graph.step_e6>INT32_MAX)return MAP_INVALID;
    v->center=bounded(v,start);v->span=12000;v->workspace=w;v->path=p;v->path_capacity=cap;
    return MAP_OK;
}
static nav_coord node_coord(const map_tile_grid *g,map_node_id id,const map_graph_node *n){
    nav_coord p;
    p.lat=clamp((int64_t)g->lat_e6+(int64_t)(id.tile/g->nx)*g->step_e6+n->y,0,INT32_MAX);
    p.lon=clamp((int64_t)g->lon_e6+(int64_t)(id.tile%g->nx)*g->step_e6+n->x,0,INT32_MAX);
    return p;
}
typedef struct {const map_tile_grid *g;nav_coord p;map_node_id found;uint64_t best;int hit;} near_ctx;
static int candidate(void *ptr,map_node_id id,const map_graph_node *n){
    near_ctx *c=ptr;nav_coord p=node_coord(c->g,id,n);
    int64_t dx=(int64_t)p.lon-c->p.lon,dy=(int64_t)p.lat-c->p.lat;
    uint64_t d=(uint64_t)(dx*dx)+(uint64_t)(dy*dy);
    if(!c->hit||d<c->best){c->hit=1;c->best=d;c->found=id;}return 0;
}
static int nearest(const map_tile_grid *g,nav_coord p,map_node_id *out){
    uint16_t x,y;int e;near_ctx c={0};c.g=g;c.p=p;
    if((e=map_grid_locate(g,p.lat,p.lon,&x,&y)))return e;
    for(int yy=(int)y-1;yy<=(int)y+1;yy++)for(int xx=(int)x-1;xx<=(int)x+1;xx++){
        if(xx<0||yy<0||xx>=g->nx||yy>=g->ny)continue;
        e=map_graph_read_tile(g,(uint32_t)yy*g->nx+(uint32_t)xx,candidate,0,&c);
        if(e!=MAP_OK&&e!=MAP_NOT_FOUND)return e;
    }
    /* Refuse snapping farther than roughly 1 km in latitude. */
    if(!c.hit||c.best>UINT64_C(9000)*9000)return MAP_NOT_FOUND;
    *out=c.found;return MAP_OK;
}
int nav_press(nav_view *v,nav_key k){
    int e;map_node_id a,b;
    if(!v||!v->span)return MAP_INVALID;
    int32_t step=(int32_t)(v->span/6);
    switch(k){
    case NAV_UP:v->center.lat=clamp((int64_t)v->center.lat+step,0,INT32_MAX);break;
    case NAV_DOWN:v->center.lat=clamp((int64_t)v->center.lat-step,0,INT32_MAX);break;
    case NAV_LEFT:v->center.lon=clamp((int64_t)v->center.lon-step,0,INT32_MAX);break;
    case NAV_RIGHT:v->center.lon=clamp((int64_t)v->center.lon+step,0,INT32_MAX);break;
    case NAV_ZOOM_IN:if(v->span>1500)v->span/=2;break;
    case NAV_ZOOM_OUT:if(v->span<384000)v->span*=2;break;
    case NAV_BACK:v->mode=NAV_PICK_START;v->route_length=0;v->route_cost=0;break;
    case NAV_OK:
        if(v->mode!=NAV_PICK_DEST){v->start=v->center;v->mode=NAV_PICK_DEST;v->route_length=0;v->route_cost=0;break;}
        v->dest=v->center;
        if((e=nearest(&v->graph,v->start,&a))||(e=nearest(&v->graph,v->dest,&b)))return e;
        e=map_route_search(&v->graph,a,b,v->workspace,v->path,v->path_capacity,&v->route_length,&v->route_cost);
        if(e)return e;
        v->mode=NAV_ROUTE_READY;break;
    default:return MAP_INVALID;
    }
    v->center=bounded(v,v->center);return MAP_OK;
}
/* Clip before calling a device drawing routine; no out-of-bounds coordinates. */
static unsigned code(const nav_screen *s,int32_t x,int32_t y){
    return (x<0?1u:x>=s->width?2u:0u)|(y<0?4u:y>=s->height?8u:0u);
}
static void line(const nav_screen *s,int32_t x,int32_t y,int32_t X,int32_t Y,uint16_t color){
    for(unsigned i=0;i<8;i++){
        unsigned a=code(s,x,y),b=code(s,X,Y),c=a?a:b;int64_t px,py,dx=(int64_t)X-x,dy=(int64_t)Y-y;
        if(!(a|b)){s->line(s->ctx,x,y,X,Y,color);return;}
        if(a&b)return;
        if(c&12){if(!dy)return;py=(c&4)?0:s->height-1;px=x+dx*(py-y)/dy;}
        else{if(!dx)return;px=(c&1)?0:s->width-1;py=y+dy*(px-x)/dx;}
        if(a){x=(int32_t)px;y=(int32_t)py;}else{X=(int32_t)px;Y=(int32_t)py;}
    }
}
static void project(const nav_view *v,const nav_screen *s,int64_t lon,int64_t lat,int32_t *x,int32_t *y){
    *x=clamp((int64_t)s->width/2+(lon-v->center.lon)*s->width/v->span,-1000000,1000000);
    *y=clamp((int64_t)s->height/2-(lat-v->center.lat)*s->width/v->span,-1000000,1000000);
}
typedef struct {const nav_view *v;const nav_screen *s;int64_t lon,lat;int32_t x,y;} draw_ctx;
static int vertex(void *ctx,uint32_t kind,uint32_t label,uint32_t flags,uint32_t i,uint32_t count,int32_t x,int32_t y){
    draw_ctx *c=ctx;int32_t X,Y;(void)kind;(void)label;(void)flags;(void)count;
    project(c->v,c->s,c->lon+x,c->lat+y,&X,&Y);
    if(i)line(c->s,c->x,c->y,X,Y,MAP_LINE);
    c->x=X;c->y=Y;return MAP_OK;
}
typedef struct {const map_tile_grid *g;map_node_id id;nav_coord p;int found;} node_ctx;
static int get_node(void *ctx,map_node_id id,const map_graph_node *n){
    node_ctx *c=ctx;if(same(id,c->id)){c->found=1;c->p=node_coord(c->g,id,n);}return 0;
}
int nav_draw(const nav_view *v,const nav_screen *s){
    if(!v||!s||!s->line||!s->clear||s->width<16||s->height<16||s->width>4096||s->height>4096||!v->span)return MAP_INVALID;
    const map_tile_grid *g=&v->layers[v->span<=24000?3:v->span<=192000?2:1];
    int64_t half=v->span/2,vert=half*s->height/s->width;
    int32_t x0=clamp(((int64_t)v->center.lon-half-g->lon_e6)/g->step_e6-1,0,g->nx-1);
    int32_t x1=clamp(((int64_t)v->center.lon+half-g->lon_e6)/g->step_e6+1,0,g->nx-1);
    int32_t y0=clamp(((int64_t)v->center.lat-vert-g->lat_e6)/g->step_e6-1,0,g->ny-1);
    int32_t y1=clamp(((int64_t)v->center.lat+vert-g->lat_e6)/g->step_e6+1,0,g->ny-1);
    if((int64_t)(x1-x0+1)*(y1-y0+1)>100)return MAP_ROUTE_LIMIT;
    s->clear(s->ctx,BG);
    for(int32_t y=y0;y<=y1;y++)for(int32_t x=x0;x<=x1;x++){
        map_section part;int e=map_grid_tile(g,(uint16_t)x,(uint16_t)y,&part);
        if(e==MAP_NOT_FOUND)continue;
        if(e)return e;
        draw_ctx c={v,s,(int64_t)g->lon_e6+(int64_t)x*g->step_e6,(int64_t)g->lat_e6+(int64_t)y*g->step_e6,0,0};
        if((e=map_geometry_read(g->source,&part,vertex,&c)))return e;
    }
    int32_t px=0,py=0;
    for(uint32_t i=0;i<v->route_length;i++){
        node_ctx c={&v->graph,v->path[i],{0,0},0};
        int e=map_graph_read_tile(&v->graph,c.id.tile,get_node,0,&c);
        if(e)return e;
        if(!c.found)return MAP_INVALID;
        int32_t x,y;project(v,s,c.p.lon,c.p.lat,&x,&y);
        if(i)line(s,px,py,x,y,ROUTE);
        px=x;py=y;
    }
    line(s,s->width/2-5,s->height/2,s->width/2+5,s->height/2,CURSOR);
    line(s,s->width/2,s->height/2-5,s->width/2,s->height/2+5,CURSOR);
    return MAP_OK;
}
