#include "thm/signed_image_verifier.hpp"
#include "thm/flash_lease_owner.hpp"
#include "thm/update_request_owner.hpp"
#include "thm/update_request_client.hpp"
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
// Public fixture key (RFC 8032 test key), never a production trust anchor.
// SHA-256 of abc and signature generated independently of the C++ encoder.
constexpr auto key=hex("d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a");
constexpr auto digest=hex("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
constexpr auto signature=hex("96f2fa92cfa91ccd4ac1482e5bfc7670ca4419e96d14909f367161f26f9ac121a76e0fdcc720c3dda0253bed14a7aaca31ab87b96f3309fb2a861d74b204a704");
constexpr c::ImageDigest old_digest{1};
constexpr c::SignedImageManifest manifest{7,3,{digest,3,c::BootSlot::b,4},{1,c::BootSlot::a,old_digest}};
constexpr c::ImageTrustPolicy policy{key,7,4,3,16};
static_assert(c::encode_manifest(manifest)==hex("544845524d494f4e2d494d472d56310000000000000000070000000000000003ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad00000000000000030100000000000000040000000000000001000100000000000000000000000000000000000000000000000000000000000000"));
template<class T> concept Port=requires(T&& t){static_cast<T&&>(t).port();};
static_assert(Port<c::SignedImageVerifier&>&&!Port<c::SignedImageVerifier>);
static_assert(!std::is_copy_constructible_v<c::SignedImageVerifier>);
struct Fixture {
    std::array<std::uint8_t,3> bytes{'a','b','c'};
    c::SignedImageManifest m{manifest};c::ImageSignature sig{signature};
    bool available{true};unsigned reads{};
    c::SignedImageSource source(){return {this,[](void* p) noexcept -> std::optional<c::SignedImageView>{
        auto& f=*static_cast<Fixture*>(p);++f.reads;
        if(!f.available)return {};
        return c::SignedImageView{f.m,f.sig,f.bytes};
    }};}
};
void crypto(){
    Fixture f;c::SignedImageVerifier v(policy,f.source());auto p=v.port();
    auto evidence=p.current(0);
    check(evidence&&evidence->image==manifest.image&&evidence->rollback==manifest.rollback&&evidence->observed_at==0&&evidence->integrity&&evidence->compatibility&&evidence->authorization,"known vector");
    for(std::size_t i=0;i<f.bytes.size();++i){f.bytes[i]^=1;check(!p.current(0),"changed image byte");f.bytes[i]^=1;}
    for(std::size_t i=0;i<f.sig.size();++i){f.sig[i]^=1;check(!p.current(0),"changed signature byte");f.sig[i]^=1;}
    auto mutate=[&](auto fn){f.m=manifest;fn(f.m);check(!p.current(0),"changed signed metadata");};
    mutate([](auto& m){++m.product;});mutate([](auto& m){++m.security_version;});
    mutate([](auto& m){--m.security_version;});mutate([](auto& m){++m.image.layout;});
    mutate([](auto& m){++m.image.bytes;});mutate([](auto& m){m.image.bytes=0;});
    mutate([](auto& m){m.image.target=c::BootSlot::a;});mutate([](auto& m){m.image.target=static_cast<c::BootSlot>(255);});
    mutate([](auto& m){m.image.digest[0]^=1;});mutate([](auto& m){m.image.digest={};});
    mutate([](auto& m){++m.rollback.generation;});mutate([](auto& m){m.rollback.generation=0;});
    mutate([](auto& m){m.rollback.slot=static_cast<c::BootSlot>(255);});mutate([](auto& m){m.rollback.digest[1]^=1;});
    mutate([](auto& m){m.rollback.digest={};});mutate([](auto& m){m.rollback.digest=m.image.digest;});
    f.m=manifest;
    f.available=false;check(!p.current(0),"unavailable no cache");f.available=true;
    check(p.current(1).has_value(),"explicit fresh read");
    auto count=f.reads;check(!p.current(0)&&!p.current(2)&&f.reads==count,"regressed clock terminal");
    c::SignedImageVerifier missing(policy,{});check(!missing.current(0),"missing source");
    c::SignedImageVerifier invalid(policy,f.source());check(!invalid.current({})&&!invalid.current(1),"missing clock terminal");
    auto reject_policy=[&](auto fn){auto pol=policy;fn(pol);c::SignedImageVerifier verifier(pol,f.source());check(!verifier.current(0),"trust policy refusal");};
    reject_policy([](auto& pol){pol.trusted_key[0]^=1;});reject_policy([](auto& pol){pol.trusted_key={};});
    reject_policy([](auto& pol){pol.product=0;});reject_policy([](auto& pol){++pol.product;});
    reject_policy([](auto& pol){pol.layout=0;});reject_policy([](auto& pol){++pol.layout;});
    reject_policy([](auto& pol){pol.minimum_security_version=0;});reject_policy([](auto& pol){++pol.minimum_security_version;});
    reject_policy([](auto& pol){pol.maximum_image_bytes=0;});reject_policy([](auto& pol){pol.maximum_image_bytes=2;});
    auto exact=policy;exact.maximum_image_bytes=3;c::SignedImageVerifier boundary(exact,f.source());check(boundary.current(0).has_value(),"exact bound");
}
void integration(){
    Fixture f;c::SignedImageVerifier verifier(policy,f.source());c::FlashLeaseOwner storage;
    struct Authority {c::MaintenanceIntent intent{1,2,3,10};c::BootEvidence boot{manifest.rollback,0,c::BootValidation::confirmed,c::BootSecurity::verified,true};bool authorized{true};} a;
    c::MaintenanceSession session({&a,[](void* p,std::optional<c::Tick>) noexcept -> std::optional<c::MaintenanceIntent>{return static_cast<Authority*>(p)->intent;}},
        {&a,[](void* p,c::MaintenanceIntent,std::optional<c::Tick>) noexcept{return static_cast<Authority*>(p)->authorized;}},storage.port());
    c::UpdateRequestOwner owner(session,{&a,[](void* p,std::optional<c::Tick>) noexcept -> std::optional<c::BootEvidence>{return static_cast<Authority*>(p)->boot;}},verifier.port());
    c::UpdateRequestClient api(owner.port());c::UpdateRequest request{a.intent,manifest.image,manifest.rollback};
    f.sig[0]^=1;check(!api.submit(request,0)&&storage.state()==c::LeaseState::idle,"bad signature no lease");f.sig=signature;
    a.authorized=false;check(!api.submit(request,0),"signature not local authority");a.authorized=true;
    auto wrong=request;++wrong.image.layout;check(!api.submit(wrong,0),"request identity differs");
    auto ticket=api.submit(request,0);check(ticket.has_value(),"real verifier wired to update");if(!ticket)return;
    check(owner.poll(0)==c::LeaseResult::held,"valid signature current");
    f.bytes[1]^=1;check(owner.poll(0)==c::LeaseResult::draining,"changed bytes revoke even same tick");
    f.bytes[1]^=1;check(owner.poll(0)==c::LeaseResult::draining,"valid bytes cannot revive drained lease");
    check(owner.complete(*ticket,true,0)==c::LeaseResult::released,"cleanup after tamper");
    check(!api.submit(request,0),"consumed intent replay");
}
}
int main(){crypto();integration();std::printf("THERMION_SOFTWARE_SIGNED_IMAGE %u/%u\n",n-failed,n);return failed?1:0;}
