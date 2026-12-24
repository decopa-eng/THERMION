// Original host-only diagnostic counter formatting witness. No wire format selected.
#include <array>
#include <charconv>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <system_error>
using U=uint64_t;
struct Counts { U values=0,wide=0,digits=0,narrow_mismatch=0; std::array<U,22> sn_ok{},tc_ok{}; };
void check(U x,Counts& c){
 char ref[21]{}; unsigned len=0; U n=x;
 do { ref[len++]=static_cast<char>('0'+n%10); n/=10; } while(n);
 for(unsigned i=0;i<len/2;++i){char t=ref[i];ref[i]=ref[len-1-i];ref[len-1-i]=t;}
 ++c.values; c.wide+=x>UINT32_MAX; c.digits+=len;
 c.narrow_mismatch+=static_cast<uint32_t>(x)!=x;
 for(unsigned cap=0;cap<=21;++cap){
  std::array<char,24> a,b; a.fill('#'); b.fill('#');
  char* p=a.data()+1; char* q=b.data()+1;
  int r=std::snprintf(p,cap,"%" PRIu64,x);
  auto t=std::to_chars(q,q+cap,x);
  if(r!=static_cast<int>(len)||a[0]!='#'||b[0]!='#')std::abort();
  for(unsigned j=cap+1;j<a.size();++j)if(a[j]!='#'||b[j]!='#')std::abort();
  if(cap){unsigned wrote=len<cap?len:cap-1;if(std::memcmp(p,ref,wrote)||p[wrote]!='\0')std::abort();}
  if(cap>len){++c.sn_ok[cap];U v=0;auto z=std::from_chars(p,p+len,v);if(z.ec!=std::errc{}||z.ptr!=p+len||v!=x)std::abort();}
  if(cap>=len){++c.tc_ok[cap];if(t.ec!=std::errc{}||t.ptr!=q+len||std::memcmp(q,ref,len))std::abort();U v=0;auto z=std::from_chars(q,t.ptr,v);if(z.ec!=std::errc{}||z.ptr!=t.ptr||v!=x)std::abort();}
  else if(t.ec!=std::errc::value_too_large||t.ptr!=q+cap)std::abort();
 }
}
int main(){
 Counts c;for(U x=0;x<=65535;++x)check(x,c);
 for(unsigned k=1;k<64;++k){U p=U{1}<<k;for(U x:{p-1,p,p+1})check(x,c);}
 for(U p=10;p<=UINT64_C(10000000000000000000);){for(U x:{p-1,p,p+1})check(x,c);if(p>UINT64_MAX/10)break;p*=10;}
 check(UINT64_MAX,c);check(UINT64_MAX-1,c);
 U seed=UINT64_C(0x9e3779b97f4a7c15);for(unsigned i=0;i<10000;++i){seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;check(seed,c);}
 std::printf("values %" PRIu64 " wide %" PRIu64 " digits %" PRIu64 " narrow %" PRIu64 "\n",c.values,c.wide,c.digits,c.narrow_mismatch);
 for(unsigned cap=0;cap<=21;++cap)std::printf("%u %" PRIu64 " %" PRIu64 "\n",cap,c.sn_ok[cap],c.tc_ok[cap]);
}
