// Original compile-only scalar specialization witnesses. No control or device APIs.
#include "R033-rounding.cpp"
#define WRAP(N,D) \
extern "C" __attribute__((used,noinline)) int trunc_##N(int n){return n/(D);} \
extern "C" __attribute__((used,noinline)) int even_##N(int n){int q=n/(D),r=n%(D),m=r<0?-r:r;return q+((m>(D)-m||(m==(D)-m&&q%2!=0))?(n<0?-1:1):0);}
WRAP(d2,2)
WRAP(d3,3)
WRAP(d8,8)
WRAP(d10,10)
WRAP(d256,256)
