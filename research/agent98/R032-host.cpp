#include <cstdio>
#include <cstdlib>
extern "C" bool narrow8(unsigned char,unsigned char,unsigned char), promoted8(unsigned char,unsigned char,unsigned char);
extern "C" bool wrapped32(unsigned,unsigned,unsigned), subtract32(unsigned,unsigned,unsigned), wide32(unsigned,unsigned,unsigned), builtin32(unsigned,unsigned,unsigned);
int main(){
 unsigned long long total=0,wrong=0;
 for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b)for(unsigned c=0;c<256;++c){
  bool oracle=a+b<=c; bool n=narrow8(a,b,c);if(promoted8(a,b,c)!=oracle||(!n&&oracle))return 1;
  ++total;wrong+=n&&!oracle;
 }
 std::printf("u8 %llu %llu\n",total,wrong);
 const unsigned vals[]={0,1,2,127,128,255,256,65535,65536,0x7ffffffe,0x7fffffff,0x80000000,0x80000001,0xfffffffd,0xfffffffe,0xffffffff};
 total=wrong=0;
 for(auto a:vals)for(auto b:vals)for(auto c:vals){
  bool oracle=static_cast<unsigned long long>(a)+b<=c;bool w=wrapped32(a,b,c);
  if(subtract32(a,b,c)!=oracle||wide32(a,b,c)!=oracle||builtin32(a,b,c)!=oracle||(!w&&oracle))return 2;
  ++total;wrong+=w&&!oracle;
 }
 std::printf("u32 %llu %llu\n",total,wrong);
}
