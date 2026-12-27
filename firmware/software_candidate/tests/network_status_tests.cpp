#include "thm/network_status_owner.hpp"
#include "thm/network_status_consumers.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm::candidate;
namespace {unsigned n{},failed{};void check(bool b,char const* l){++n;if(!b){++failed;std::fprintf(stderr,"FAIL %s\n",l);}}
using P=LinkPhase;
template<class T> concept Port=requires(T&& t){static_cast<T&&>(t).port();};
static_assert(Port<NetworkStatusOwner&>&&!Port<NetworkStatusOwner>);
static_assert(!std::is_copy_constructible_v<NetworkStatusOwner>);
}
int main(){
    NetworkStatusOwner wifi(5);ApiNetworkView api(wifi.port());ProvisioningNetworkView setup(wifi.port());DiagnosticsNetworkView diag(wifi.port());
    check(!api.identity(0)&&!setup.associated(0)&&!diag.observe(0),"initial unknown");
    check(wifi.submit({{1,0},1,0,P::associated},0),"association");
    check(!api.identity(0)&&setup.associated(0)&&diag.observe(0).has_value(),"association distinct from IP");
    check(wifi.submit({{1,1},2,1,P::addressed},1),"address");
    check(api.identity(1)==NetworkIdentity{1,1},"actual API provider");
    check(setup.associated(1)&&diag.observe(1).has_value(),"actual consumers");
    check(!wifi.submit({{1,1},2,1,P::addressed},1),"replay");
    check(wifi.submit({{1,2},3,2,P::addressed},2)&&api.identity(2)==NetworkIdentity{1,2},"IP replacement");
    check(wifi.submit({{1,0},4,3,P::associated},3)&&!api.identity(3),"IP loss");
    check(!wifi.submit({{1,2},5,3,P::addressed},3)&&!setup.associated(3),"retired IP not reused");
    check(!wifi.submit({{1,3},6,3,P::addressed},3),"retired link not reused");
    check(wifi.submit({{2,1},1,4,P::addressed},4),"new link");
    check(!wifi.submit({{1,0},99,4,P::disconnected},4)&&api.identity(4)==NetworkIdentity{2,1},"old disconnect ignored");
    check(api.identity(9).has_value()&&!api.identity(10),"exclusive stale boundary");
    check(!wifi.submit({{2,2},2,10,P::addressed},10),"expired link no revival");
    check(wifi.submit({{3,1},1,10,P::addressed},10),"fresh link");
    check(!wifi.submit({{3,2},2,9,P::addressed},10)&&!api.identity(10),"stale current event retires");
    check(wifi.submit({{4,0},1,10,P::associated},10),"new association");
    check(wifi.submit({{4,0},2,11,P::disconnected},11)&&!diag.observe(11),"disconnect");
    check(!wifi.submit({{4,1},3,11,P::addressed},11),"no revival");
    check(wifi.submit({{5,1},1,11,P::addressed},11),"new addressed link");
    check(!wifi.submit({{5,1},2,11,static_cast<P>(255)},11)&&!api.identity(11),"invalid enum retires");
    check(wifi.submit({{6,1},1,11,P::addressed},11),"recovery");
    check(!api.identity(10)&&!wifi.submit({{7,1},1,12,P::addressed},12),"clock terminal");
    NetworkStatusOwner missing(5);check(missing.submit({{1,1},1,0,P::addressed},0),"missing clock fixture");
    check(!missing.current({})&&!missing.submit({{2,1},1,1,P::addressed},1),"missing clock terminal");
    NetworkStatusOwner zero(0);check(!zero.submit({{1,1},1,0,P::addressed},0),"zero age");
    ApiNetworkView absent(NetworkStatusPort{});ProvisioningNetworkView absent_setup(NetworkStatusPort{});DiagnosticsNetworkView absent_diag(NetworkStatusPort{});
    check(!absent.identity(0)&&!absent_setup.associated(0)&&!absent_diag.observe(0),"missing ports");
    constexpr auto max=std::numeric_limits<NetworkTick>::max();NetworkStatusOwner top(5);
    check(top.submit({{max,max},max,max,P::addressed},max)&&top.current(max).has_value(),"integer ceiling");
    check(!top.submit({{max,max},1,max,P::addressed},max),"no sequence wrap");
    std::printf("THERMION_SOFTWARE_NETWORK_STATUS %u/%u\n",n-failed,n);return failed?1:0;
}
