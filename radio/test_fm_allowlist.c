#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include "fm_allowlist.c"
int main(void) {
    unsigned accepted = 0;
    for (uint32_t f=0; f<=UINT16_MAX; ++f) {
        int expected=(f==921||f==928||f==930||f==1025||f==1076);
        uint16_t out=0xFFFF;
        assert(fm_allowed(f)==expected);
        assert(fm_request(f,&out)==expected);
        assert(out==(expected?f:0xFFFF));
        assert(fm_allowed(fm_restore(f)));
        assert(fm_allowed(fm_next(f,1)));
        assert(fm_allowed(fm_next(f,0)));
        accepted+=expected;
    }
    assert(accepted==5);
    assert(!fm_request(928,NULL));
    assert(!fm_allowed(UINT32_MAX));
    assert(fm_restore(875)==928);
    assert(fm_next(1076,1)==921);
    assert(fm_next(921,0)==1076);
    uint16_t stations[5]={0};
    assert(fm_presets(stations,5)==5);
    for(size_t i=0;i<5;i++) assert(stations[i]==approved[i]);
    assert(fm_presets(NULL,5)==0);
    return 0;
}
