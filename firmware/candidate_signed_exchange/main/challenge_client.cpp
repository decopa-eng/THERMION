#include "challenge_client.hpp"
#include <sodium.h>
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy{bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
}
ChallengeClient::ChallengeClient(CredentialPort c,AuthKey const& pin,AuthKey const& seed,ChallengeEntropyPort e) noexcept:
    credentials_(c),entropy_(e),pin_(pin){
    AuthKey derived{};
    static_assert(crypto_sign_SECRETKEYBYTES==64&&crypto_sign_SEEDBYTES==32&&crypto_sign_PUBLICKEYBYTES==32);
    // Consume caller-owned seed and snapshot the pin before invoking the
    // credential provider. A callback may mutate the caller's input storage.
    // Do not retain a second copy of the seed.
    if(!nonzero_auth_bytes(seed)||!entropy_.context||!entropy_.fill||sodium_init()<0||
       crypto_core_ed25519_is_valid_point(pin_.data())!=1||
       crypto_sign_seed_keypair(derived.data(),secret_.data(),seed.data())!=0||
       derived==pin_){retire();return;}
    bound_=credentials_.current();
    if(!bound_||!bound_->generation||!bound_->network.link||!bound_->network.address||
       !bound_->session||!bound_->expiry||bound_->lane!=TransportLane::http||
       (!bound_->status&&!bound_->stop)||!nonzero_auth_bytes(bound_->epoch)||
       derived!=bound_->key){retire();return;}
    ready_=true;
}
ChallengeClient::ChallengeClient(PeerProvisionOwner& owner,AuthKey const& seed,ChallengeEntropyPort entropy) noexcept:
    ChallengeClient(owner.checked_port(),owner.pin_snapshot(),seed,entropy){
    if(!bound_||!owner.matches_pair(*bound_,pin_))retire();
    else provisioned_=true;
}
ChallengeClient::~ChallengeClient(){retire();}
void ChallengeClient::retire() noexcept {
    ready_=false;retired_=true;pending_.reset();bound_.reset();
    sodium_memzero(secret_.data(),secret_.size());
    sodium_memzero(recent_entropy_.data(),sizeof(recent_entropy_));
    entropy_slot_=0;
}
bool ChallengeClient::observe(std::optional<NetworkTick> now) noexcept {
    if(!ready_||retired_)return false;
    if(!now||(last_now_&&*now<*last_now_)||!bound_||credentials_.current()!=bound_){
        retire();return false;
    }
    last_now_=now;
    if(pending_&&(pending_->expired(*now)||!signing_current()))pending_.reset();
    return true;
}
PeerProvisionOwner* ChallengeClient::provision_owner() const noexcept {
    // Only the explicit bound constructor sets this flag, and its immutable
    // checked credential port context is the original provisioning owner.
    return provisioned_?const_cast<PeerProvisionOwner*>(static_cast<PeerProvisionOwner const*>(credentials_.context)):nullptr;
}
bool ChallengeClient::signing_current() const noexcept {
    auto const* owner=provision_owner();
    return !owner||(bound_&&owner->signed_operation_current(*bound_,watermark_));
}
bool ChallengeClient::owns_pending(SessionToken token) const noexcept {
    return pending_&&bound_&&token.lane==bound_->lane&&token.network==bound_->network&&
        token.session==bound_->session&&token.operation&&token.operation==watermark_;
}
bool ChallengeClient::request_allowed(ApiRequest const& request) const noexcept {
    auto const token=request.token;
    return bound_&&token.lane==TransportLane::http&&token.network==bound_->network&&token.session==bound_->session&&
        token.operation&&token.operation>watermark_&&
        (!provision_owner()||provision_owner()->operation_available(*bound_,token.operation,true))&&
        request.expiry&&request.expiry<=bound_->expiry&&
        ((request.operation==ApiOperation::status&&bound_->status&&!request.mode_generation)||
         (request.operation==ApiOperation::stop&&bound_->stop&&request.mode_generation));
}
bool ChallengeClient::preflight(ApiRequest const& request,NetworkTick deadline,
    std::optional<NetworkTick> now) noexcept {
    if(busy_)return false;
    Busy busy(busy_);
    return observe(now)&&!pending_&&deadline>*now&&request_allowed(request);
}
std::optional<ChallengeRequestBytes> ChallengeClient::begin(ApiRequest request,NetworkTick deadline,
    std::optional<NetworkTick> now) noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    if(!observe(now)||pending_||deadline<=*now||!request_allowed(request))return {};
    auto const token=request.token;
    if(auto* owner=provision_owner();owner&&!owner->consume_operation(*bound_,token.operation,true))return {};
    watermark_=token.operation; // Never retry an operation reserved for entropy/signing.
    ChallengeEntropy supplied{};
    if(!entropy_.fill(entropy_.context,supplied)){retire();return {};}
    // Never consume provider-writable storage after another callback.
    const ChallengeEntropy random=supplied;
    bool nonzero=false;for(auto byte:random)if(byte)nonzero=true;
    if(!nonzero){retire();return {};}
    for(auto const& sample:recent_entropy_){
        if(sample==random){retire();return {};}
    }
    if(credentials_.current()!=bound_){retire();return {};}
    recent_entropy_[entropy_slot_]=random;
    entropy_slot_=(entropy_slot_+1)%recent_entropy_.size();
    // Preserve the sampled entropy history even if a newer client consumed
    // an operation inside the entropy or credential provider callback.
    if(!signing_current())return {};
    ChallengeRequest wire{{bound_->generation,bound_->epoch,request,{}},{},{}};
    for(std::size_t i=0;i<random.size();++i)wire.challenge[i]=random[i];
    // Distinct within this owner by operation; detect repeated samples
    // within the bounded recent window. Across lifetimes trust the source.
    for(unsigned i=0;i<8;++i)wire.challenge[random.size()+i]=static_cast<std::uint8_t>(token.operation>>(56U-8U*i));
    {
        auto const auth=encode_auth(wire.proof);
        unsigned long long length{};
        if(crypto_sign_detached(wire.proof.signature.data(),&length,auth.data(),
           static_cast<unsigned long long>(auth.size()),secret_.data())!=0||length!=wire.proof.signature.size()){retire();return {};}
    }
    {
        auto const message=challenge_auth(pin_,wire.proof,wire.challenge);
        unsigned long long length{};
        if(crypto_sign_detached(wire.binding.data(),&length,message.data(),
           static_cast<unsigned long long>(message.size()),secret_.data())!=0||length!=wire.binding.size()){retire();return {};}
    }
    auto encoded=encode_challenge_request(wire);
    if(!encoded){retire();return {};}
    pending_.emplace(pin_,wire.proof,wire.challenge,deadline,now);
    return encoded;
}
std::optional<VerifiedReplyClaim> ChallengeClient::finish(std::span<std::uint8_t const> bytes,bool eof,
    std::optional<NetworkTick> now) noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    // Take a bounded byte snapshot before provider callbacks.
    std::array<std::uint8_t,259> snapshot{};
    const bool fits=bytes.size()<=snapshot.size();
    const auto size=fits?bytes.size():std::size_t{};
    if(fits)for(std::size_t i=0;i<size;++i)snapshot[i]=bytes[i];
    if(!observe(now)||!pending_)return {};
    auto reply=finish_challenge_reply(*pending_,std::span(snapshot).first(size),eof&&fits,now);
    pending_.reset();return reply;
}
bool ChallengeClient::awaiting(std::optional<NetworkTick> now) noexcept {
    if(busy_)return false;
    Busy busy(busy_);
    return observe(now)&&pending_.has_value();
}
bool ChallengeClient::cancel(std::optional<NetworkTick> now) noexcept {
    if(busy_)return false;
    Busy busy(busy_);
    if(!observe(now)||!pending_)return false;
    pending_.reset();return true;
}
}
