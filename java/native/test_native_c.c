#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "jar_native.h"
#include "fixture.h"
static int read_mem(void *ctx,uint32_t off,uint8_t *dst,size_t n){
    (void)ctx;
    if(off>sizeof(fixture)||n>sizeof(fixture)-off)return -1;
    memcpy(dst,fixture+off,n);return 0;
}
int main(void){
    uint8_t scratch[2048];size_t used=0;uint32_t result=0;
    v2000_archive a={0,read_mem,sizeof(fixture)};
    assert(v2000_jar_read_class(&a,"Demo.class",scratch,sizeof(scratch),&used)==0);
    assert(v2000_class_run(scratch,used,"answer",1000,&result)==0&&result==42);
    assert(v2000_jar_read_class(&a,"Wrong.class",scratch,sizeof(scratch),&used)==JAR_NOT_FOUND);
    assert(v2000_jar_read_class(&a,"Demo.class",scratch,1,&used)==JAR_LIMIT);
    puts("Native C JAR/class smoke test passed (42).");
}
