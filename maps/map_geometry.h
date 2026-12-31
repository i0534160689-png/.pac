#ifndef V2000_MAP_GEOMETRY_H
#define V2000_MAP_GEOMETRY_H
#include "map_data.h"
/* Geometry layers 1–4. Coordinates are signed tile-local units, not verified GPS units.
 * A new feature begins at index=0. No heap or full-tile allocation. */
typedef int (*map_vertex_cb)(void *ctx,uint32_t kind,uint32_t label,uint32_t flags,uint32_t index,uint32_t count,int32_t x,int32_t y);
int map_geometry_read(const map_source *,const map_section *,map_vertex_cb,void *);
#endif
