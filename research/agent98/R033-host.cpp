#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <limits>
extern "C" int trunc_q(int,int),floor_q(int,int),nearest_away_q(int,int),nearest_even_q(int,int);
struct Counts {long long total=0, nonintegral=0, ties=0, away_even=0, trunc_floor=0, trunc_near=0, trunc_error=0, floor_error=0, away_error=0, even_error=0;};
void check(int n,int d,Counts& c){
 const long long N=n,D=d,A=N<0?-N:N,S=N<0?-1:1;
 const long long fq=N>=0?N/D:-((A+D-1)/D);
 const long long aq=S*((2*A+D)/(2*D));
 long long eq=aq;
 if(2*(A%D)==D && (aq%2)!=0)eq-=S;
 const long long tq=S*(A/D);
 int t=trunc_q(n,d),f=floor_q(n,d),a=nearest_away_q(n,d),e=nearest_even_q(n,d);
 if(t!=tq||f!=fq||a!=aq||e!=eq)std::abort();
 ++c.total;c.nonintegral+=N%D!=0;c.ties+=2*(A%D)==D;c.away_even+=a!=e;c.trunc_floor+=t!=f;c.trunc_near+=t!=e;
 c.trunc_error+=t*D-N;c.floor_error+=f*D-N;c.away_error+=a*D-N;c.even_error+=e*D-N;
}
void print(const char* name, const Counts& c){std::printf("%s %lld %lld %lld %lld %lld %lld %lld %lld %lld %lld\n",name,c.total,c.nonintegral,c.ties,c.away_even,c.trunc_floor,c.trunc_near,c.trunc_error,c.floor_error,c.away_error,c.even_error);}
int main(){Counts grid,edges;for(int n=-4096;n<=4096;++n)for(int d=1;d<=256;++d)check(n,d,grid);
 const int ns[]={INT32_MIN,INT32_MIN+1,-65536,-32769,-32768,-257,-256,-1,0,1,255,256,32767,32768,65535,INT32_MAX-1,INT32_MAX};
 const int ds[]={1,2,3,7,255,256,257,32767,65536,INT32_MAX-1,INT32_MAX};
 for(int n:ns)for(int d:ds)check(n,d,edges);
 print("grid",grid);print("edges",edges);
}
