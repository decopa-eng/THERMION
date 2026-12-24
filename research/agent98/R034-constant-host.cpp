// Original host-only comparison of constant and runtime divisor expressions.
#include <cstdio>
#include <climits>
extern "C" int trunc_q(int,int), nearest_even_q(int,int);
#define DECL(N) extern "C" int trunc_##N(int),even_##N(int);
DECL(d2) DECL(d3) DECL(d8) DECL(d10) DECL(d256)
struct Row{int d;int(*t)(int);int(*e)(int);};
int main(){
 const Row rows[]={{2,trunc_d2,even_d2},{3,trunc_d3,even_d3},{8,trunc_d8,even_d8},{10,trunc_d10,even_d10},{256,trunc_d256,even_d256}};
 for(const auto& r:rows){
  unsigned count=0;
  auto test=[&](int n){
   long long m=n<0?-(long long)n:n,d=r.d,q=m/d,rem=m%d;
   long long s=n<0?-1:1;
   int t=(int)(s*q),e=(int)(s*(q+(2*rem>d||(2*rem==d&&q%2))));
   ++count;return r.t(n)==t&&r.e(n)==e&&trunc_q(n,r.d)==t&&nearest_even_q(n,r.d)==e;
  };
  for(int n=-32768;n<=32767;++n)if(!test(n))return 1;
  const int edges[]={INT_MIN,INT_MIN+1,INT_MAX-1,INT_MAX}; for(int n:edges)if(!test(n))return 2;
  std::printf("%d %u\n",r.d,count);
 }
}
