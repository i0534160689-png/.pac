/* Original experimental integer bytecode engine. Not a CLDC/MIDP JVM.
 * Freestanding, no heap or external calls. Only the listed opcodes execute.
 * The caller supplies a Code attribute's bytes and declared limits.
 */
#include <stdint.h>
#include <stddef.h>

enum { VM_OK=0, VM_BAD=-1, VM_UNSUPPORTED=-2, VM_LIMIT=-3 };
enum { MAX_STACK=64, MAX_LOCALS=32, MAX_CODE=65535 };

/* All integer arithmetic uses unsigned wrapping, as required for Java int.
 * Comparisons use a sign-bit transform instead of implementation-defined casts. */
static int slt(uint32_t a,uint32_t b) {
    return (a^0x80000000u)<(b^0x80000000u);
}
static uint32_t sx8(uint8_t n) { return n&128u ? 0xffffff00u|n:n; }
static uint32_t sx16(uint32_t n) { return n&32768u ? 0xffff0000u|n:n; }

static size_t width(uint8_t op) {
    if ((op>=0x02 && op<=0x08) || (op>=0x1a && op<=0x1d) ||
        (op>=0x3b && op<=0x3e) || op==0x57 || op==0x59 ||
        op==0x60 || op==0x64 || op==0x68 || op==0x74 ||
        op==0x78 || op==0x7a || op==0x7c || op==0x7e ||
        op==0x80 || op==0x82 || op==0xac || op==0x00) return 1;
    if(op==0x10 || op==0x15 || op==0x36) return 2;
    if(op==0x11 || op==0x84 || (op>=0x99 && op<=0xa4) || op==0xa7) return 3;
    return 0;
}

/* Branches may only land on a recognized instruction start. */
static int start(const uint8_t *c,size_t n,size_t target) {
    size_t i=0;
    while(i<n) {
        size_t w=width(c[i]); if(!w || w>n-i)return 0;
        if(i==target)return 1;
        i+=w;
    }
    return 0;
}
int v2000_run_int(const uint8_t *code,size_t len,unsigned stack_limit,
                  unsigned local_limit,uint32_t steps,uint32_t *result) {
    uint32_t stack[MAX_STACK],locals[MAX_LOCALS],valid=0;
    size_t pc=0,sp=0,i;
    if(!code||!result||!len||len>MAX_CODE||!stack_limit||stack_limit>MAX_STACK||
       local_limit>MAX_LOCALS) return VM_BAD;
    for(i=0;i<len;) {
        size_t w=width(code[i]); if(!w)return VM_UNSUPPORTED;
        if(w>len-i)return VM_BAD;
        i+=w;
    }
#define PUSH(X) do { if(sp>=stack_limit)return VM_BAD;stack[sp++]=(X); } while(0)
#define POP(X) do { if(!sp)return VM_BAD;(X)=stack[--sp]; } while(0)
    while(steps--) {
        uint32_t a,b,v; unsigned idx; int take=0;
        size_t here=pc;
        if(pc>=len)return VM_BAD;
        uint8_t op=code[pc++];
        if(op>=0x02 && op<=0x08) { PUSH((uint32_t)op-3u); continue; }
        if(op==0x10) { PUSH(sx8(code[pc++])); continue; }
        if(op==0x11) { v=((uint32_t)code[pc]<<8)|code[pc+1];pc+=2;PUSH(sx16(v));continue; }
        if(op==0x15 || (op>=0x1a && op<=0x1d)) {
            idx=op==0x15?code[pc++]:op-0x1a;
            if(idx>=local_limit || !(valid&(1u<<idx)))return VM_BAD;
            PUSH(locals[idx]);continue;
        }
        if(op==0x36 || (op>=0x3b && op<=0x3e)) {
            idx=op==0x36?code[pc++]:op-0x3b;
            if(idx>=local_limit)return VM_BAD;
            POP(v);locals[idx]=v;valid|=1u<<idx;continue;
        }
        if(op==0x84) {
            idx=code[pc++];v=sx8(code[pc++]);
            if(idx>=local_limit || !(valid&(1u<<idx)))return VM_BAD;
            locals[idx]+=v;continue;
        }
        if(op==0x00)continue;
        if(op==0x57){POP(v);continue;}
        if(op==0x59){if(!sp)return VM_BAD;v=stack[sp-1];PUSH(v);continue;}
        if(op==0xac){POP(v);if(sp)return VM_BAD;*result=v;return VM_OK;}
        if(op==0x74){POP(v);PUSH(0u-v);continue;}
        if(op>=0x99 && op<=0xa4) {
            POP(b); a=0;
            if(op>=0x9f)POP(a); else {a=b;b=0;}
            switch((op>=0x9f)?op-0x9f:op-0x99) {
              case 0:take=a==b;break;case 1:take=a!=b;break;
              case 2:take=slt(a,b);break;case 3:take=!slt(a,b);break;
              case 4:take=slt(b,a);break;case 5:take=!slt(b,a);break;
            }
        } else if(op==0xa7)take=1;
        else {
            POP(b);POP(a);
            switch(op) {
              case 0x60:v=a+b;break;case 0x64:v=a-b;break;
              case 0x68:v=a*b;break;case 0x78:v=a<<(b&31u);break;
              case 0x7c:v=a>>(b&31u);break;
              case 0x7a:idx=b&31u;v=a>>idx;
                if(idx&&(a&0x80000000u))v|=0xffffffffu<<(32u-idx);
                break;
              case 0x7e:v=a&b;break;case 0x80:v=a|b;break;
              case 0x82:v=a^b;break;default:return VM_UNSUPPORTED;
            }
            PUSH(v);continue;
        }
        v=sx16(((uint32_t)code[pc]<<8)|code[pc+1]);pc+=2;
        if(take) {
            /* unsigned calculation wraps, then range check catches negative targets */
            uint32_t target=(uint32_t)here+v;
            if(target>=len||!start(code,len,target))return VM_BAD;
            pc=target;
        }
    }
    return VM_LIMIT;
#undef PUSH
#undef POP
}
