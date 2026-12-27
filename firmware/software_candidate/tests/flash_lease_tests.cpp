#include "thm/flash_lease_owner.hpp"
#include "thm/update_lease_session.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm::candidate;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using R=LeaseResult;
template<class T> concept HasPort=requires(T&& t){static_cast<T&&>(t).port();};
static_assert(HasPort<FlashLeaseOwner&>);
static_assert(!HasPort<FlashLeaseOwner>);
static_assert(!std::is_copy_constructible_v<UpdateLeaseSession>);
}
int main(){
    FlashLeaseOwner storage;UpdateLeaseSession a(storage.port()),b(storage.port());
    check(!a.begin(0,0),"exclusive expiry");
    auto t=a.begin(5,0);
    check(t&&t->sequence==1,"first lease");
    if(!t)return 1;
    check(a.status(0)==R::held,"held");
    check(!b.begin(6,0),"serialized");
    check(!a.begin(6,0),"no replacement");
    check(b.complete(*t,true,0)==R::refused,"other consumer no completion");
    check(a.complete({2},true,0)==R::refused,"wrong callback");
    check(a.status(4)==R::held,"before expiry");
    check(a.status(5)==R::draining&&storage.state()==LeaseState::draining,"expiry drains");
    check(!b.begin(10,5),"no grant while draining");
    check(a.complete(*t,false,5)==R::draining,"unconfirmed cleanup");
    check(!b.begin(10,5),"still blocked");
    check(a.complete(*t,true,5)==R::released,"explicit quiescence");
    check(a.complete(*t,true,5)==R::refused,"duplicate completion");
    auto u=b.begin(10,5);check(u&&u->sequence==2,"new lease");
    if(!u)return 1;
    check(storage.complete(*t,true,5)==R::refused,"stale storage callback");
    check(b.status(5)==R::held,"old callback no mutation");
    check(b.interrupt(6)==R::draining,"explicit interrupt");
    check(!a.begin(12,6),"interrupt no immediate reuse");
    check(b.complete(*u,true,6)==R::released,"drain release");
    t=a.begin(12,6);check(t&&t->sequence==3,"third");
    if(!t)return 1;
    check(a.complete(*t,true,7)==R::released,"ordinary completion");
    t=a.begin(12,7);check(t.has_value(),"clock case");
    check(a.status(6)==R::refused&&storage.state()==LeaseState::terminal,"regressed clock terminal");
    check(!b.begin(20,8),"no revival");
    check(t&&a.complete(*t,true,8)==R::refused,"terminal completion refused");
    FlashLeaseOwner missing;UpdateLeaseSession c(missing.port());
    check(c.begin(5,0).has_value(),"missing clock fixture");
    check(c.status({})==R::refused&&missing.state()==LeaseState::terminal,"missing time terminal");
    UpdateLeaseSession absent({});
    check(!absent.begin(5,0)&&absent.status(0)==R::refused,"absent port");
    auto broken=missing.port();broken.complete_fn=nullptr;
    UpdateLeaseSession partial(broken);check(!partial.begin(5,0),"partial port");
    FlashLeaseOwner upper;UpdateLeaseSession top(upper.port());
    constexpr auto max=std::numeric_limits<Tick>::max();
    auto last=top.begin(max,max-1);
    check(last&&top.status(max-1)==R::held,"upper tick");
    check(last&&top.status(max)==R::draining&&top.complete(*last,true,max)==R::released,"upper tick release");
    check(!top.begin(max,max),"no expiry overflow");
    FlashLeaseOwner retained;
    {UpdateLeaseSession scope(retained.port());check(scope.begin(5,0).has_value(),"scope owns");}
    UpdateLeaseSession contender(retained.port());
    check(!contender.begin(10,1)&&!contender.begin(10,5),"destruction never assumes quiescence");
    std::printf("THERMION_SOFTWARE_FLASH_LEASE %u/%u\n",n-failed,n);
    return failed?1:0;
}
