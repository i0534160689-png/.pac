#ifndef V2000_MAP_DATA_H
#define V2000_MAP_DATA_H
#include <stddef.h>
#include <stdint.h>
typedef int (*map_read_at)(void *ctx,uint32_t off,uint8_t *buf,size_t n);
typedef struct { void *ctx; map_read_at read; uint32_t size; } map_source;
typedef struct { uint32_t offset,size; } map_section;
typedef struct { int32_t lat_e6,lon_e6; uint32_t raw_quality; } cell_estimate;
enum { MAP_OK=0, MAP_INVALID=-1, MAP_IO=-2, MAP_NOT_FOUND=-3 };
/* ILMP or ILBS v1 section containers. Does not decode routing graph. */
int map_open_section(const map_source *s,uint8_t id,map_section *result);
/* UCL1 fallback location table keyed by MCC/MNC/area code. Not GPS. */
int map_cell_estimate(const map_source *s,uint16_t mcc,uint16_t mnc,uint32_t area,cell_estimate *out);
#endif
