// Original host-only wide-domain quotient transition sampling. No device operations.
#include <array>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
extern "C" int trunc_q(int,int),nearest_even_q(int,int);
#define DECL(N) extern "C" int trunc_##N(int),even_##N(int);
DECL(d2) DECL(d3) DECL(d8) DECL(d10) DECL(d256)
struct Row{int d;int(*t)(int);int(*e)(int);};
int main(){
 const Row rows[]={{2,trunc_d2,even_d2},{3,trunc_d3,even_d3},{8,trunc_d8,even_d8},{10,trunc_d10,even_d10},{256,trunc_d256,even_d256}};
 for(const auto& r:rows){
  const int64_t d=r.d, qmax=INT_MAX/d; unsigned long long count=0,shift=0;
  for(int sign:{-1,1})for(int i=0;i<=1024;++i){
   const int64_t q=qmax*i/1024;
   // Sample adjacent integer and half-integer quotient transitions.
   for(int64_t delta:std::array<int64_t,6>{-1,0,1,d/2-1,d/2,d/2+1}){
    int64_t n=sign*(q*d+delta); if(n<INT_MIN||n>INT_MAX)continue;
    const int64_t m=n<0?-n:n,s=n<0?-1:1;
    const int64_t t=s*(m/d),rem=m%d;
    const int64_t e=t+s*(2*rem>d||(2*rem==d&&(m/d)%2));
    const int x=static_cast<int>(n);
    if(r.t(x)!=t||trunc_q(x,r.d)!=t||r.e(x)!=e||nearest_even_q(x,r.d)!=e)std::abort();
    ++count;
    if(n+2*d<=INT_MAX){
      // Nearest-even is equivariant under an even-integer quotient shift.
      if(r.e(static_cast<int>(n+2*d))!=e+2)std::abort();
      ++shift;
    }
   }
  }
  std::printf("%d %llu %llu\n",r.d,count,shift);
 }
}
