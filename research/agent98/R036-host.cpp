#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <utility>
#include <climits>
extern "C" bool mixed_lt(int,unsigned),cast_lt(int,unsigned),math_lt(int,unsigned),wide_lt(int,unsigned),nonnegative_lt(int,unsigned),small_lt(signed char,unsigned char);
struct Counts {unsigned long long total=0,negative=0,mixed_fp=0,mixed_fn=0,domain_fp=0,domain_fn=0,mathematical_true=0,domain_true=0;};
void check(int a,unsigned b,Counts& c){
 bool m=static_cast<long long>(a)<static_cast<long long>(b),d=a>=0&&m;
 bool x=mixed_lt(a,b),y=cast_lt(a,b),z=math_lt(a,b),w=wide_lt(a,b),v=nonnegative_lt(a,b),s=std::cmp_less(a,b);
 if(x!=y||z!=m||w!=m||s!=m||v!=d)std::abort();
 ++c.total;c.negative+=a<0;c.mixed_fp+=x&&!m;c.mixed_fn+=!x&&m;c.domain_fp+=x&&!d;c.domain_fn+=!x&&d;c.mathematical_true+=m;c.domain_true+=d;
}
void print(const char* n,const Counts& c){std::printf("%s %llu %llu %llu %llu %llu %llu %llu %llu\n",n,c.total,c.negative,c.mixed_fp,c.mixed_fn,c.domain_fp,c.domain_fn,c.mathematical_true,c.domain_true);}
int main(){
 unsigned small=0,small_true=0;for(int a=-128;a<=127;++a)for(int b=0;b<=255;++b){bool m=a<b;if(small_lt(static_cast<signed char>(a),static_cast<unsigned char>(b))!=m)std::abort();++small;small_true+=m;}
 std::printf("small %u %u\n",small,small_true);
 const unsigned caps[]={0,1,2,127,128,255,256,32767,32768,65535,65536,0x7fffffffU,0x80000000U,0xfffffffdU,0xfffffffeU,0xffffffffU};
 Counts grid,edges;for(int a=-32768;a<=32767;++a)for(unsigned b:caps)check(a,b,grid);
 const int as[]={INT_MIN,INT_MIN+1,-65536,-32769,-32768,-257,-256,-128,-2,-1,0,1,127,128,255,256,32767,32768,65535,INT_MAX-1,INT_MAX};
 for(int a:as)for(unsigned b:caps)check(a,b,edges);
 print("grid",grid);print("edges",edges);
}
