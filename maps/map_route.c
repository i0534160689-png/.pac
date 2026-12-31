#include "map_route.h"
#include <limits.h>
#define NONE UINT32_MAX
typedef struct {map_route_workspace *w;uint32_t n,h,active;int found;} search;
static int same(map_node_id a,map_node_id b){return a.tile==b.tile&&a.node==b.node;}
static uint32_t hash_id(map_node_id a){return (a.tile*0x9e3779b1u)^(a.node*0x85ebca6bu);}
static int lookup(search *s,map_node_id id,uint32_t *idx){
    map_route_workspace *w=s->w;
    uint32_t k=hash_id(id)&(w->hash_capacity-1);
    while(w->hash[k]!=NONE){
        if(same(w->records[w->hash[k]].id,id)){*idx=w->hash[k];return 0;}
        k=(k+1)&(w->hash_capacity-1);
    }
    if(s->n==w->capacity)return MAP_ROUTE_LIMIT;
    *idx=s->n++;w->hash[k]=*idx;
    w->records[*idx]=(map_route_record){id,NONE,NONE,NONE};return 0;
}
static int less(search *s,uint32_t a,uint32_t b){return s->w->records[a].cost<s->w->records[b].cost;}
static void swap(search *s,uint32_t a,uint32_t b){
    uint32_t *h=s->w->heap,t=h[a];h[a]=h[b];h[b]=t;
    s->w->records[h[a]].heap_pos=a;s->w->records[h[b]].heap_pos=b;
}
static void up(search *s,uint32_t i){
    uint32_t *h=s->w->heap;
    while(i){uint32_t p=(i-1)/2;if(!less(s,h[i],h[p]))break;swap(s,i,p);i=p;}
}
static void push(search *s,uint32_t k){
    uint32_t p=s->w->records[k].heap_pos;
    if(p==NONE){p=s->h++;s->w->heap[p]=k;s->w->records[k].heap_pos=p;}
    up(s,p);
}
static uint32_t pop(search *s){
    uint32_t *h=s->w->heap,u=h[0];s->w->records[u].heap_pos=NONE;
    if(--s->h){
        h[0]=h[s->h];s->w->records[h[0]].heap_pos=0;
        uint32_t i=0;
        for(;;){uint32_t l=2*i+1,r=l+1,b=i;
            if(l<s->h&&less(s,h[l],h[b]))b=l;
            if(r<s->h&&less(s,h[r],h[b]))b=r;
            if(b==i)break;
            swap(s,i,b);i=b;
        }
    }
    return u;
}
static int nc(void *ctx,map_node_id id,const map_graph_node *n){
    search *s=ctx;(void)n;
    if(same(id,s->w->records[s->active].id))s->found=1;
    return 0;
}
static int ec(void *ctx,map_node_id id,const map_graph_edge *ed){
    search *s=ctx;map_route_record *u=&s->w->records[s->active];uint32_t v,c;int e;
    if(!same(id,u->id))return 0;
    if(ed->cost>=NONE-u->cost)return MAP_INVALID;
    c=u->cost+ed->cost;
    if((e=lookup(s,ed->target,&v)))return e;
    if(c<s->w->records[v].cost){
        s->w->records[v].cost=c;s->w->records[v].parent=s->active;push(s,v);
    }
    return 0;
}
int map_route_search(const map_tile_grid *g,map_node_id start,map_node_id end,map_route_workspace *w,map_node_id *path,uint32_t path_capacity,uint32_t *path_length,uint32_t *cost){
    search s={0};uint32_t k,n,cur;int e;
    if(!g||!w||!path||!path_length||!cost||!w->records||!w->heap||!w->hash||!w->capacity||w->capacity>UINT32_MAX/2||w->hash_capacity<2*w->capacity||(w->hash_capacity&(w->hash_capacity-1)))return MAP_INVALID;
    *path_length=0;*cost=0;
    s.w=w;for(uint32_t i=0;i<w->hash_capacity;i++)w->hash[i]=NONE;
    if((e=lookup(&s,start,&k)))return e;
    w->records[k].cost=0;push(&s,k);
    while(s.h){
        k=pop(&s);s.active=k;s.found=0;
        /* Validate that the selected node actually exists, even start==goal. */
        if((e=map_graph_read_tile(g,w->records[k].id.tile,nc,same(w->records[k].id,end)?0:ec,&s)))return e;
        if(!s.found)return MAP_INVALID;
        if(same(w->records[k].id,end)){
            for(cur=k,n=0;cur!=NONE;cur=w->records[cur].parent){
                if(n==path_capacity||n==s.n)return MAP_ROUTE_LIMIT;
                n++;
            }
            *path_length=n;*cost=w->records[k].cost;
            for(cur=k;cur!=NONE;cur=w->records[cur].parent)path[--n]=w->records[cur].id;
            return MAP_OK;
        }
    }
    return MAP_ROUTE_NO_PATH;
}
