#ifndef V2000_NAV_VIEW_H
#define V2000_NAV_VIEW_H
#include "map_route.h"
/* Platform-neutral keypad and drawing adapter. No Java or network. */
typedef enum {NAV_UP,NAV_DOWN,NAV_LEFT,NAV_RIGHT,NAV_ZOOM_IN,NAV_ZOOM_OUT,NAV_OK,NAV_BACK} nav_key;
typedef enum {NAV_PICK_START,NAV_PICK_DEST,NAV_ROUTE_READY} nav_mode;
typedef struct { int32_t lat,lon; } nav_coord;
typedef struct {
    int32_t width,height;
    void *ctx;
    void (*clear)(void *,uint16_t);
    void (*line)(void *,int32_t,int32_t,int32_t,int32_t,uint16_t);
} nav_screen;
typedef struct {
    map_tile_grid layers[4],graph;
    nav_coord center,start,dest;
    uint32_t span,route_length,route_cost;
    nav_mode mode;
    map_node_id *path;
    uint32_t path_capacity;
    map_route_workspace *workspace;
} nav_view;
int nav_open(nav_view *,const map_source *,nav_coord,map_route_workspace *,map_node_id *,uint32_t);
int nav_press(nav_view *,nav_key);
int nav_draw(const nav_view *,const nav_screen *);
#endif
