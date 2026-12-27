#include "thm/flash_completion_witness.hpp"
#include <cstdio>
using namespace thm::candidate;
int main(){
 unsigned n=0,f=0;auto check=[&](bool ok){++n;if(!ok){++f;std::fprintf(stderr,"FAIL %u\n",n);}};
 FlashLeaseOwner owner;FlashCompletionWitness witness(owner);auto p=witness.port();auto e=witness.evidence();
 check(!e.current());auto a=p.acquire(10,0);check(a.has_value());if(!a)return 1;
 check(p.complete({a->sequence+1},true,0)==LeaseResult::refused&&!e.current());
 check(p.complete(*a,true,0)==LeaseResult::released);auto r=e.current();
 check(r&&r->ticket==a&&r->observed_at==0&&r->disposition==CompletionDisposition::held_release);
 auto b=p.acquire(5,1);check(b.has_value()&&!e.current());if(!b)return 1;
 check(p.check(*b,1)==LeaseResult::held);check(p.cancel(*b,1)==LeaseResult::draining);
 check(p.complete(*b,true,1)==LeaseResult::released);r=e.current();
 check(r&&r->ticket==b&&r->disposition==CompletionDisposition::drained_release);
 auto c=p.acquire(3,2);check(c.has_value()&&!e.current());if(!c)return 1;
 check(p.complete(*c,true,3)==LeaseResult::released);r=e.current();
 check(r&&r->ticket==c&&r->observed_at==3&&r->disposition==CompletionDisposition::drained_release);
 check(p.complete(*c,true,3)==LeaseResult::refused&&!e.current());
 auto d=p.acquire(10,4);check(d.has_value());if(!d)return 1;
 check(p.complete(*d,false,4)==LeaseResult::draining&&!e.current());
 check(p.complete(*d,true,4)==LeaseResult::released);r=e.current();
 check(r&&r->disposition==CompletionDisposition::drained_release);
 auto z=p.acquire(10,5);check(z.has_value()&&!e.current());if(!z)return 1;
 check(p.complete(*z,true,4)==LeaseResult::refused&&!e.current()&&owner.state()==LeaseState::terminal);
 check(!p.acquire(20,6));
 std::printf("THERMION_LOCAL_COMPLETION_WITNESS %u/%u\n",n-f,n);return f?1:0;
}
