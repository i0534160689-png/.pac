#ifndef V2000_MAP_ROUTE_H
#define V2000_MAP_ROUTE_H
#include "map_graph.h"
enum {MAP_ROUTE_LIMIT=-4,MAP_ROUTE_NO_PATH=-5};
typedef struct {map_node_id id;uint32_t cost,parent,heap_pos;} map_route_record;
typedef struct {
    map_route_record *records;
    uint32_t *heap,*hash;
    uint32_t capacity,hash_capacity;
} map_route_workspace;
/* Bounded, caller-allocated shortest path over raw graph costs.
 * hash_capacity must be a power of two and at least twice capacity.
 * Not a certified road-navigation policy: ignores unresolved restrictions/weights. */
int map_route_search(const map_tile_grid *,map_node_id start,map_node_id end,
                     map_route_workspace *,map_node_id *path,uint32_t path_capacity,
                     uint32_t *path_length,uint32_t *cost);
#endif
