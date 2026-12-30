#ifndef V2000_JAR_NATIVE_H
#define V2000_JAR_NATIVE_H
#include <stdint.h>
#include <stddef.h>
/* Return 0 only when exactly n bytes were read. No writes or network access. */
typedef int (*v2000_read_at)(void *ctx,uint32_t off,uint8_t *dst,size_t n);
typedef struct { void *ctx; v2000_read_at read_at; uint32_t size; } v2000_archive;
enum { JAR_OK=0, JAR_INVALID=-10, JAR_UNSUPPORTED=-11, JAR_NOT_FOUND=-12, JAR_LIMIT=-13, JAR_IO=-14 };
/* ZIP methods 0 (stored) and 8 (DEFLATE); caller owns scratch buffer. */
int v2000_jar_read_class(const v2000_archive *src,const char *entry,uint8_t *scratch,size_t capacity,size_t *used);
/* Execute only one no-argument static ()I method; no JVM object model. */
int v2000_class_run(const uint8_t *data,size_t len,const char *method,uint32_t steps,uint32_t *out);
#endif
