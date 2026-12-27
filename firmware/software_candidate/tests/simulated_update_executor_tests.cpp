#include "thm/simulated_update_executor.hpp"
#include "thm/maintenance_config_owner.hpp"
#include <cstdio>
#include <type_traits>
namespace c=thm::candidate;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
template<std::size_t N> constexpr auto hex(char const (&s)[N]) {
    static_assert(N%2==1);std::array<std::uint8_t,(N-1)/2> out{};
    auto digit=[](char a){return static_cast<unsigned>(a>='a'?a-'a'+10:a-'0');};
    for(std::size_t i=0;i<out.size();++i)out[i]=static_cast<std::uint8_t>(digit(s[2*i])*16+digit(s[2*i+1]));
    return out;
}
constexpr auto key=hex("d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a");
constexpr auto digest=hex("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
constexpr auto old_digest=hex("cba06b5736faf67e54b07b561eae94395e774c517a7d910a54369e1263ccfbd4");
constexpr auto signature=hex("465e3ea24964037fad12f22e2dc3a979c484046cce5640b6f1b8f92ea498d5f63fd21154e8d0600d5f75bbc2cb41731b5bedabd44e731b357de37beab74bf407");
constexpr c::BootIdentity initial{1,c::BootSlot::a,old_digest};
constexpr c::SignedImageManifest manifest{7,3,{digest,3,c::BootSlot::b,4},initial};
constexpr c::ImageTrustPolicy policy{key,7,4,3,16};
constexpr std::array<std::uint8_t,3> original{'o','l','d'};
using P=c::SimUpdatePhase;using V=c::SimBootVerdict;using M=c::MaintenancePhase;
using Executor=c::SimulatedUpdateExecutor<8>;
static_assert(!std::is_copy_constructible_v<Executor>);
struct Fixture {
    c::UpdateRequest req{{1,2,3,10},manifest.image,initial};
    c::MaintenanceConfigRecord record{3,2,42};
    std::array<std::uint8_t,3> bytes{'a','b','c'};
    bool allowed{true},config_available{true};unsigned safety_reads{},revoke_at{};
    c::MaintenanceConfigOwner config{{this,[](void* p) noexcept -> std::optional<c::MaintenanceConfigRecord>{
        auto& f=*static_cast<Fixture*>(p);return f.config_available?std::optional{f.record}:std::nullopt;
    },nullptr},{req.image,req.rollback,{1,2},{1,2},2}};
    Executor exec{policy,initial,original,{this,[](void* p,std::optional<c::Tick>) noexcept -> std::optional<c::MaintenanceIntent>{
        return static_cast<Fixture*>(p)->req.intent;
    }},{this,[](void* p,c::MaintenanceIntent,std::optional<c::Tick>) noexcept{
        auto& f=*static_cast<Fixture*>(p);++f.safety_reads;return f.allowed&&(!f.revoke_at||f.safety_reads<f.revoke_at);
    }},config.port()};
    Fixture(){check(config.reload(0),"load config");}
    c::SignedImageView image(){return {manifest,signature,bytes};}
    std::optional<c::FlashTicket> begin(){return exec.begin(req,image(),0);}
    bool select(){auto t=begin();return t&&exec.write(*t,0,3,0)&&exec.finish(*t,0);}
};
void success(){
    Fixture f;
    check(f.exec.running()==initial&&f.exec.phase()==P::idle,"original running");
    auto bad=f.image();bad.signature[0]^=1;check(!f.exec.begin(f.req,bad,0),"bad signature");
    f.bytes[0]^=1;check(!f.begin(),"bad bytes");f.bytes[0]^=1;
    f.allowed=false;check(!f.begin(),"local authority required");f.allowed=true;
    auto t=f.begin();check(t.has_value(),"admitted");if(!t)return;
    f.bytes.fill(0); // caller mutation cannot alter private verified staging
    check(!f.exec.begin(f.req,f.image(),0),"parallel refused");
    check(!f.exec.write({t->sequence+1},0,1,0)&&f.exec.written()==0,"foreign ticket");
    check(f.exec.write(*t,0,1,0)&&f.exec.written()==1,"first write");
    check(f.exec.running()==initial,"old still running");
    check(!f.exec.boot_candidate(9,0),"no partial boot");
    check(f.exec.write(*t,1,2,1)&&f.exec.written()==3,"second write");
    check(f.exec.finish(*t,1)&&f.exec.phase()==P::selected,"verified readback and selection");
    check(f.exec.running()==initial&&f.exec.status(1).phase==M::selected,"selection not boot");
    check(!f.exec.boot_candidate(1,1),"invalid deadline");
    check(f.exec.boot_candidate(5,2)&&f.exec.phase()==P::pending,"pending boot");
    check(f.exec.running()==c::BootIdentity{2,c::BootSlot::b,digest}&&f.exec.status(2).phase==M::running_pending,"exact candidate identity");
    check(!f.exec.assess(V::unknown,3)&&f.exec.phase()==P::pending,"unknown not confirmed");
    check(f.exec.assess(V::healthy,4)&&f.exec.phase()==P::confirmed&&f.exec.status(4).phase==M::confirmed,"explicit confirmation");
    check(!f.exec.assess(V::failed,4)&&!f.exec.boot_candidate(7,4),"no repeated transition");
}
void failures(){
    {Fixture f;auto t=f.begin();check(t&&f.exec.write(*t,0,1,0),"partial fixture");if(!t)return;
    check(!f.exec.finish(*t,0)&&f.exec.phase()==P::aborted&&f.exec.written()==0&&f.exec.running()==initial,"incomplete drain preserves original");}
    {Fixture f;auto t=f.begin();if(!t){check(false,"begin");return;}
    check(!f.exec.write(*t,0,std::numeric_limits<std::size_t>::max(),0)&&f.exec.phase()==P::aborted,"overflow rejected");}
    {Fixture f;auto t=f.begin();if(!t){check(false,"begin");return;}
    check(f.exec.write(*t,0,2,0)&&!f.exec.write(*t,1,1,0)&&f.exec.phase()==P::aborted,"overlapping write");}
    {Fixture f;auto t=f.begin();if(!t){check(false,"begin");return;}
    check(!f.exec.write(*t,0,1,10)&&f.exec.phase()==P::aborted&&f.exec.running()==initial,"lease expiry");}
    {Fixture f;auto t=f.begin();if(!t){check(false,"begin");return;}
    check(f.exec.write(*t,0,1,0),"partial before revoke");f.allowed=false;
    check(!f.exec.write(*t,1,2,1)&&f.exec.phase()==P::aborted&&f.exec.running()==initial,"revoked before next write");}
    {Fixture f;auto t=f.begin();if(!t){check(false,"begin");return;}
    check(f.exec.write(*t,0,3,0),"complete before nested revoke");f.revoke_at=f.safety_reads+2;
    check(!f.exec.finish(*t,0)&&f.exec.phase()==P::aborted&&f.exec.running()==initial,"nested revoke cannot select");}
    {Fixture f;auto t=f.begin();if(!t){check(false,"begin");return;}
    check(!f.exec.abort({t->sequence+1},0)&&f.exec.phase()==P::writing,"foreign cancel");
    check(f.exec.abort(*t,0)&&f.exec.phase()==P::aborted&&f.exec.written()==0,"explicit cancel");}
    {Fixture f;auto t=f.begin();if(!t){check(false,"begin");return;}
    check(f.exec.write(*t,0,1,1)&&!f.exec.write(*t,1,2,0)&&f.exec.phase()==P::unknown&&!f.exec.running(),"clock regression terminal");
    check(f.exec.status(1).phase==M::unknown,"no stale status");}
    {Fixture f;check(f.select(),"selected fixture");f.config_available=false;
    check(!f.exec.boot_candidate(5,1)&&f.exec.phase()==P::unknown,"config loss prevents candidate boot");}
}
void recovery(){
    for(auto verdict:{V::failed,V::unknown,V::healthy}){
        Fixture f;check(f.select()&&f.exec.boot_candidate(5,1),"rollback fixture");
        auto now=verdict==V::failed?2U:5U;
        check(f.exec.assess(verdict,now)&&f.exec.phase()==P::rolled_back,"failure or deadline rolls back");
        check(f.exec.running()==c::BootIdentity{3,c::BootSlot::a,old_digest}&&f.exec.status(now).phase==M::rolled_back&&f.exec.written()==0,"original restored and candidate retired");
        check(!f.exec.assess(V::healthy,now),"retired pending assessment");
    }
    Fixture f;check(f.select()&&f.exec.boot_candidate(5,1),"config loss pending fixture");f.config_available=false;
    check(!f.exec.assess(V::failed,2)&&f.exec.phase()==P::unknown&&!f.exec.running(),"unknown rollback compatibility not inferred");
    Fixture lost;check(lost.select()&&lost.exec.boot_candidate(5,1),"unknown verdict config loss fixture");lost.config_available=false;
    check(!lost.exec.assess(V::unknown,2)&&lost.exec.phase()==P::unknown,"unknown verdict does not hide config loss");
    Executor bad(policy,initial,std::array<std::uint8_t,3>{1,2,3},{},{},{});
    check(bad.phase()==P::unknown&&!bad.running(),"invalid original digest");
    c::SimulatedUpdateExecutor<2> small(policy,initial,original,{},{},{});
    check(small.phase()==P::unknown,"original capacity bound");
    auto high=initial;high.generation=std::numeric_limits<std::uint64_t>::max()-1;
    Executor exhausted(policy,high,original,{},{},{});
    check(exhausted.phase()==P::unknown,"reserve rollback generation");
}
}
int main(){success();failures();recovery();std::printf("THERMION_SOFTWARE_SIM_UPDATE %u/%u\n",n-failed,n);return failed?1:0;}
