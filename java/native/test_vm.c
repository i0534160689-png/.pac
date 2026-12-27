#include <assert.h>
#include <stdio.h>
#include "v2000_vm.c"
#define RUN(c,s,l,b) v2000_run_int(c,sizeof(c),s,l,b,&out)
int main(void) {
    uint32_t out=0;
    const uint8_t sum[]={0x10,40,0x05,0x60,0xac};
    assert(RUN(sum,2,0,20)==VM_OK && out==42);
    const uint8_t loop[]={0x03,0x3b,0x03,0x3c,0x1a,0x10,10,0xa2,0,13,
      0x1b,0x1a,0x60,0x3c,0x84,0,1,0xa7,0xff,0xf3,0x1b,0xac};
    assert(RUN(loop,2,2,200)==VM_OK && out==45);
    const uint8_t wrap[]={0x02,0x04,0x60,0xac};
    assert(RUN(wrap,2,0,10)==VM_OK && out==0);
    const uint8_t shift[]={0x10,0x80,0x04,0x7a,0xac};
    assert(RUN(shift,2,0,10)==VM_OK && out==0xffffffc0u);
    const uint8_t bad[]={0x60,0xac};
    assert(RUN(bad,2,0,10)==VM_BAD);
    const uint8_t jump[]={0xa7,0,1,0xac};
    assert(RUN(jump,2,0,10)==VM_BAD);
    const uint8_t infinite[]={0xa7,0,0};
    assert(RUN(infinite,2,0,5)==VM_LIMIT);
    const uint8_t no_local[]={0x1a,0xac};
    assert(RUN(no_local,2,1,5)==VM_BAD);
    const uint8_t unsupported[]={0xb6,0,0,0xac};
    assert(RUN(unsupported,2,0,5)==VM_UNSUPPORTED);
    const uint8_t trunc[]={0x11,0};
    assert(RUN(trunc,2,0,5)==VM_BAD);
    const uint8_t overflow[]={0x04,0x04,0x60,0xac};
    assert(RUN(overflow,1,0,5)==VM_BAD);
    puts("11 bytecode core tests passed");return 0;
}
