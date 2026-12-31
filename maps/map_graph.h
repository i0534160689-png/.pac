#ifndef V2000_MAP_GRAPH_H
#define V2000_MAP_GRAPH_H
#include "map_tiles.h"
typedef struct {uint32_t tile,node;} map_node_id;
typedef struct {uint32_t x,y,flags,extra1,extra2,degree;} map_graph_node;
typedef struct {map_node_id target;uint32_t cost,attr,label,points;} map_graph_edge;
typedef int (*map_node_cb)(void *,map_node_id,const map_graph_node *);
typedef int (*map_edge_cb)(void *,map_node_id,const map_graph_edge *);
/* Raw graph section 6. Edge cost and flags are not yet certified for driving. */
int map_graph_read_tile(const map_tile_grid *,uint32_t tile,map_node_cb,map_edge_cb,void *);
#endif
