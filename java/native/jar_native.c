#include "jar_native.h"
extern int v2000_inflate(const v2000_archive *,uint32_t,uint32_t,uint8_t *,size_t);
extern int v2000_run_int(const uint8_t*,size_t,unsigned,unsigned,uint32_t,uint32_t*);
static uint32_t le(const uint8_t *x,unsigned n){uint32_t v=0;while(n){--n;v=(v<<8)|x[n];}return v;}
static int rd(const v2000_archive *s,uint32_t off,uint8_t *dst,size_t n){
    if(off>s->size||n>s->size-off)return JAR_INVALID;
    return s->read_at(s->ctx,off,dst,n)==0?0:JAR_IO;
}
static uint32_t crc(const uint8_t *p,size_t n){
    uint32_t v=0xffffffffu;
    while(n--){v^=*p++;for(unsigned i=0;i<8;i++)v=(v>>1)^(0xedb88320u & (0u-(v&1u)));}
    return ~v;
}
static size_t bounded_len(const char *s,size_t max){size_t n=0;while(n<max&&s[n])++n;return n;}
static int same(const uint8_t *a,const char *b,size_t n){while(n--)if(*a++!=(uint8_t)*b++)return 0;return 1;}
int v2000_jar_read_class(const v2000_archive *s,const char *entry,uint8_t *buf,size_t cap,size_t *used){
    uint8_t h[46], name[256];uint32_t end,cd,size,at,chosen=0,chosen_crc=0,chosen_size=0,packed=0;unsigned chosen_method=0,chosen_flags=0;int found=0;
    if(!s||!s->read_at||!entry||!buf||!used||s->size<22||s->size>16u*1024u*1024u)return JAR_INVALID;
    size_t wanted=bounded_len(entry,sizeof(name));if(!wanted||wanted==sizeof(name))return JAR_LIMIT;
    end=s->size-22;
    /* Max 1024 comment bytes, no ZIP64/multidisk. */
    for(unsigned i=0;;i++){
        int e=rd(s,end,h,22);if(e)return e;
        if(le(h,4)==0x06054b50u&&le(h+20,2)==s->size-end-22)break;
        if(i==1024||!end)return JAR_INVALID;
        --end;
    }
    unsigned count=le(h+10,2);
    if(le(h+4,4)||le(h+8,2)!=count||count>4096)return JAR_UNSUPPORTED;
    size=le(h+12,4);cd=le(h+16,4);
    if(cd>end||size!=end-cd)return JAR_INVALID;
    at=cd;
    for(unsigned i=0;i<count;i++){
        if(at>end||end-at<46)return JAR_INVALID;
        int e=rd(s,at,h,46);if(e)return e;
        if(le(h,4)!=0x02014b50u)return JAR_INVALID;
        unsigned nl=le(h+28,2),xl=le(h+30,2),cl=le(h+32,2);
        uint32_t advance=46u+nl+xl+cl;
        if(advance>end-at)return JAR_INVALID;
        if(nl==wanted){
            e=rd(s,at+46,name,nl);if(e)return e;
            if(same(name,entry,wanted)){
                if(found++)return JAR_INVALID;
                unsigned flags=le(h+8,2),method=le(h+10,2);
                if((flags&~0x080eu)||(method!=0&&method!=8)||le(h+34,2))return JAR_UNSUPPORTED;
                chosen_method=method;chosen_flags=flags;
                chosen_size=le(h+24,4);chosen_crc=le(h+16,4);chosen=le(h+42,4);
                packed=le(h+20,4);if(method==0&&packed!=chosen_size)return JAR_INVALID;
            }
        }
        at+=advance;
    }
    if(at!=end)return JAR_INVALID;
    if(!found)return JAR_NOT_FOUND;
    if(chosen_size>cap||chosen_size>65535u)return JAR_LIMIT;
    if(chosen>cd||30u>cd-chosen)return JAR_INVALID;
    int e=rd(s,chosen,h,30);if(e)return e;
    if(le(h,4)!=0x04034b50u||le(h+8,2)!=chosen_method||le(h+6,2)!=chosen_flags||le(h+26,2)!=wanted)return JAR_INVALID;
    uint32_t data=chosen+30u+wanted+le(h+28,2);
    if(data>cd||packed>cd-data)return JAR_INVALID;
    e=rd(s,chosen+30,name,wanted);if(e)return e;
    if(!same(name,entry,wanted))return JAR_INVALID;
    if(!(le(h+6,2)&8u)&&(le(h+14,4)!=chosen_crc||le(h+18,4)!=packed||le(h+22,4)!=chosen_size))return JAR_INVALID;
    e=chosen_method==8?v2000_inflate(s,data,packed,buf,chosen_size):rd(s,data,buf,chosen_size);if(e)return e;
    if(crc(buf,chosen_size)!=chosen_crc)return JAR_INVALID;
    *used=chosen_size;return JAR_OK;
}

typedef struct {const uint8_t *p;size_t n,pos;int bad;} cur;
static const uint8_t *take(cur *c,size_t n){
    if(c->bad||n>c->n-c->pos){c->bad=1;return 0;}
    const uint8_t *p=c->p+c->pos;c->pos+=n;return p;
}
static uint32_t be(cur *c,unsigned n){const uint8_t *p=take(c,n);uint32_t r=0;if(!p)return 0;while(n--)r=(r<<8)|*p++;return r;}
/* Parse one old-format constant. Utf8 contents stay in original class buffer. */
static int cp_entry(cur *c,unsigned *i,const uint8_t **str,size_t *len){
    unsigned tag=be(c,1);*str=0;*len=0;
    switch(tag){
        case 1:*len=be(c,2);*str=take(c,*len);break;
        case 3:case 4:case 9:case 10:case 11:case 12:take(c,4);break;
        case 5:case 6:take(c,8);++*i;break;
        case 7:case 8:take(c,2);break;
        default:return 0;
    }
    return !c->bad;
}
static int utf_is(cur pool,unsigned count,unsigned index,const char *text){
    if(!index||index>=count)return 0;
    for(unsigned i=1;i<count;i++){
        unsigned slot=i;const uint8_t *s;size_t n;
        if(!cp_entry(&pool,&i,&s,&n))return 0;
        if(slot==index)return s&&bounded_len(text,n+1)==n&&same(s,text,n);
    }
    return 0;
}
static int skip_attributes(cur *c){
    unsigned n=be(c,2);if(n>4096)return 0;
    while(n--&&!c->bad){be(c,2);uint32_t size=be(c,4);take(c,size);}
    return !c->bad;
}
int v2000_class_run(const uint8_t *data,size_t len,const char *method,uint32_t steps,uint32_t *out){
    if(!data||!method||!out||len<10||len>65535||!steps||bounded_len(method,256)==256)return JAR_INVALID;
    cur c={data,len,0,0};
    if(be(&c,4)!=0xcafebabeu)return JAR_INVALID;
    be(&c,2);unsigned version=be(&c,2),count=be(&c,2);
    if(version<45||version>48||!count||count>4096)return JAR_UNSUPPORTED;
    cur pool=c;
    for(unsigned i=1;i<count;i++){const uint8_t *s;size_t n;if(!cp_entry(&c,&i,&s,&n)||i>=count)return JAR_INVALID;}
    take(&c,6);unsigned interfaces=be(&c,2);take(&c,interfaces*2u);
    unsigned fields=be(&c,2);if(fields>4096)return JAR_LIMIT;
    while(fields--&&!c.bad){take(&c,6);if(!skip_attributes(&c))return JAR_INVALID;}
    unsigned methods=be(&c,2);if(methods>4096)return JAR_LIMIT;
    const uint8_t *code=0;size_t code_len=0;unsigned stack=0,locals=0;
    while(methods--&&!c.bad){
        unsigned flags=be(&c,2),name=be(&c,2),desc=be(&c,2),attrs=be(&c,2);
        if(attrs>4096)return JAR_LIMIT;
        int match=(flags&8u)&&!(flags&(0x100u|0x400u))&&utf_is(pool,count,name,method)&&utf_is(pool,count,desc,"()I");
        while(attrs--&&!c.bad){
            unsigned key=be(&c,2);uint32_t n=be(&c,4);const uint8_t *body=take(&c,n);
            if(!body)return JAR_INVALID;
            if(match&&utf_is(pool,count,key,"Code")){
                if(code)return JAR_INVALID;
                cur m={body,n,0,0};
                stack=be(&m,2);locals=be(&m,2);code_len=be(&m,4);code=take(&m,code_len);
                if(!code||!code_len||be(&m,2)!=0)return JAR_UNSUPPORTED;
                if(!skip_attributes(&m)||m.pos!=m.n)return JAR_INVALID;
            }
        }
    }
    if(!skip_attributes(&c)||c.pos!=c.n)return JAR_INVALID;
    if(!code)return JAR_NOT_FOUND;
    return v2000_run_int(code,code_len,stack,locals,steps,out);
}
