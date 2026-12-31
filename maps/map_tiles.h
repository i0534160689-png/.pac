#ifndef V2000_MAP_TILES_H
#define V2000_MAP_TILES_H
#include "map_data.h"
typedef struct {
    const map_source *source;
    map_section section;
    uint32_t lat_e6, lon_e6, step_e6;
    uint16_t nx, ny;
    uint8_t type;
} map_tile_grid;
int map_grid_open(const map_source *,uint8_t section,map_tile_grid *);
int map_grid_tile(const map_tile_grid *,uint16_t x,uint16_t y,map_section *);
/* Geographic lookup, no GPS dependency; coordinates are integer microdegrees. */
int map_grid_locate(const map_tile_grid *,int32_t lat,int32_t lon,uint16_t *x,uint16_t *y);
#endif
