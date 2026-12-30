/* Original bounded raw DEFLATE decoder for ZIP method 8. No heap or libc. */
#include "jar_native.h"
typedef struct {const v2000_archive *s;uint32_t next,end;uint8_t buf[128];unsigned pos,len,nb;uint32_t bits;int error;} reader;
static uint32_t bits(reader *r,unsigned n){
    while(r->nb<n){
        if(r->pos==r->len){
            if(r->next==r->end){r->error=JAR_INVALID;return 0;}
            uint32_t k=r->end-r->next;if(k>sizeof(r->buf))k=sizeof(r->buf);
            if(r->s->read_at(r->s->ctx,r->next,r->buf,k)){r->error=JAR_IO;return 0;}
            r->next+=k;r->len=k;r->pos=0;
        }
        r->bits|=(uint32_t)r->buf[r->pos++]<<r->nb;r->nb+=8;
    }
    uint32_t v=r->bits&((1u<<n)-1u);r->bits>>=n;r->nb-=n;return v;
}
typedef struct {uint16_t count[16],sym[288];} huff;
/* Canonical lengths (at most 15 bits); reject oversubscribed trees. */
static int build(huff *h,const uint8_t *len,unsigned n){
    unsigned off[16];int left=1;
    for(unsigned i=0;i<16;i++)h->count[i]=0;
    for(unsigned i=0;i<n;i++){if(len[i]>15)return 0;++h->count[len[i]];}
    for(unsigned i=1;i<=15;i++){left=2*left-h->count[i];if(left<0)return 0;}
    off[1]=0;
    for(unsigned i=1;i<15;i++)off[i+1]=off[i]+h->count[i];
    for(unsigned i=0;i<n;i++)if(len[i])h->sym[off[len[i]]++]=(uint16_t)i;
    return 1;
}
static int symbol(reader *r,const huff *h){
    unsigned code=0,first=0,index=0;
    for(unsigned len=1;len<=15;len++){
        code=(code<<1)|bits(r,1);
        if(r->error)return -1;
        unsigned count=h->count[len];
        if(code>=first&&code-first<count)return h->sym[index+code-first];
        index+=count;first=(first+count)<<1;
    }
    return -1;
}
static int trees(reader *r,huff *lit,huff *dist,unsigned type){
    uint8_t lengths[320];
    if(type==1){
        for(unsigned i=0;i<288;i++)lengths[i]=(i<144)?8:(i<256)?9:(i<280)?7:8;
        if(!build(lit,lengths,288))return 0;
        for(unsigned i=0;i<32;i++)lengths[i]=5;
        return build(dist,lengths,32);
    }
    unsigned nl=bits(r,5)+257,nd=bits(r,5)+1,nc=bits(r,4)+4;
    if(r->error||nl>286||nd>32)return 0;
    static const uint8_t order[19]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
    uint8_t cl[19];for(unsigned i=0;i<19;i++)cl[i]=0;
    for(unsigned i=0;i<nc;i++)cl[order[i]]=(uint8_t)bits(r,3);
    huff codes;
    if(r->error||!build(&codes,cl,19))return 0;
    unsigned i=0;
    while(i<nl+nd){
        int s=symbol(r,&codes);if(s<0)return 0;
        if(s<16){lengths[i++]=(uint8_t)s;continue;}
        unsigned n;uint8_t v=0;
        if(s==16){if(!i)return 0;v=lengths[i-1];n=bits(r,2)+3;}
        else if(s==17)n=bits(r,3)+3;
        else if(s==18)n=bits(r,7)+11;
        else return 0;
        if(r->error||n>nl+nd-i)return 0;
        while(n--)lengths[i++]=v;
    }
    return lengths[256]&&build(lit,lengths,nl)&&build(dist,lengths+nl,nd);
}
int v2000_inflate(const v2000_archive *src,uint32_t off,uint32_t len,uint8_t *out,size_t size){
    if(!src||!out||off>src->size||len>src->size-off)return JAR_INVALID;
    reader r;r.s=src;r.next=off;r.end=off+len;r.pos=0;r.len=0;r.nb=0;r.bits=0;r.error=0;
    size_t pos=0;unsigned final=0,blocks=0;
    static const uint16_t lb[29]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
    static const uint8_t le[29]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
    static const uint16_t db[30]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
    while(!final){
        if(++blocks>65536)return JAR_LIMIT;
        final=bits(&r,1);unsigned type=bits(&r,2);if(r.error)return r.error;
        if(type==0){
            r.bits=0;r.nb=0;
            unsigned n=bits(&r,16),inv=bits(&r,16);
            if(r.error)return r.error;
            if((n^inv)!=65535u||n>size-pos)return JAR_INVALID;
            while(n--){out[pos++]=(uint8_t)bits(&r,8);if(r.error)return r.error;}
            continue;
        }
        if(type==3)return JAR_INVALID;
        huff lit,dist;if(!trees(&r,&lit,&dist,type))return r.error?r.error:JAR_INVALID;
        for(;;){
            int s=symbol(&r,&lit);if(s<0)return r.error?r.error:JAR_INVALID;
            if(s<256){if(pos==size)return JAR_INVALID;out[pos++]=(uint8_t)s;continue;}
            if(s==256)break;
            if(s>285)return JAR_INVALID;
            s-=257;unsigned n=lb[s]+bits(&r,le[s]);
            int d=symbol(&r,&dist);if(d<0||d>29)return r.error?r.error:JAR_INVALID;
            unsigned ex=d<4?0:(unsigned)d/2u-1u;
            unsigned back=db[d]+bits(&r,ex);
            if(r.error)return r.error;
            if(back>pos||n>size-pos)return JAR_INVALID;
            while(n--){out[pos]=out[pos-back];++pos;}
        }
    }
    if(pos!=size||r.next-(r.len-r.pos)!=r.end)return JAR_INVALID;
    return JAR_OK;
}
