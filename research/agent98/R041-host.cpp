#include "R041-fifo.hpp"
#include <array>
#include <deque>
#include <cstdio>
#include <cstdlib>
#include <cstring>
struct Counts{unsigned long long push=0,accept=0,reject=0,pop=0,empty=0,copies=0,bytes=0,split=0,drain=0;};
template<class Q> void trace(const unsigned* ops,unsigned len,Counts& c){Q q{};Stats s{};std::deque<std::array<u8,256>> payloads;std::deque<u16> sizes;unsigned used=0;const u16 lengths[]={0,16,64,128,256};u8 input[256],output[256];
 auto pop=[&](bool drain){auto before=s.calls;u16 n=q.pop(output,s);if(sizes.empty()){if(n)std::abort();++c.empty;return;}if(n!=sizes.front()||std::memcmp(output,payloads.front().data(),n))std::abort();used-=n;sizes.pop_front();payloads.pop_front();++c.pop;c.drain+=drain;c.split+=s.calls-before>1;};
 for(unsigned i=0;i<len;++i){unsigned op=ops[i];if(!op){pop(false);continue;}u16 n=lengths[op];std::array<u8,256> ref{};for(unsigned j=0;j<n;++j)input[j]=ref[j]=static_cast<u8>(i*37+j*13+op);bool expect=sizes.size()<4&&used+n<=Q::capacity;auto before=s.calls;auto oldbytes=s.bytes;bool got=q.push(input,n,s);if(got!=expect)std::abort();++c.push;if(got){++c.accept;used+=n;sizes.push_back(n);payloads.push_back(ref);c.split+=s.calls-before>1;}else{++c.reject;if(s.calls!=before||s.bytes!=oldbytes)std::abort();}}
 while(!sizes.empty()){pop(true);}
 if(q.pop(output,s)!=0||used||c.pop!=c.accept){std::abort();}
 c.copies+=s.calls;c.bytes+=s.bytes;}
template<class Q> void run(const char* name){Counts c{};unsigned ops[8];for(unsigned t=0;t<390625;++t){unsigned x=t;for(auto& op:ops){op=x%5;x/=5;}trace<Q>(ops,8,c);}std::printf("%s %zu %llu %llu %llu %llu %llu %llu %llu %llu %llu\n",name,sizeof(Q),c.push,c.accept,c.reject,c.pop,c.empty,c.copies,c.bytes,c.split,c.drain);}
int main(){run<Fixed>("fixed");run<Arena<1024>>("arena1024");run<Arena<384>>("arena384");}
