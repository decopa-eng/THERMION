#include "candidate_application.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
#include "platform_clock.hpp"
#include <sodium.h>
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy{bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
struct WipeSeeds{AuthKey& a;AuthKey& b;~WipeSeeds(){sodium_memzero(a.data(),a.size());sodium_memzero(b.data(),b.size());}};
}
CandidateApplication::~CandidateApplication(){close();}
bool CandidateApplication::refresh() noexcept {
    const auto now=platform_monotonic_tick();
    // This application deliberately has no physical source or qualified
    // protection evidence. No caller can substitute a ready mode port.
    decision_=safety_.evaluate({now,sensor_.snapshot(now),config_,
        modes_.view().generation,modes_.view().stop_asserted(),
        thm::MockEvidence::unknown,thm::MockEvidence::unknown,thm::MockEvidence::unknown,
        thm::MockEvidence::unknown,thm::MockEvidence::unknown,thm::MockEvidence::unknown});
    const bool captured=status_.capture({now,config_,false,!decision_.inhibited()});
    if(!captured||!now||!modes_.view().stop_asserted()||modes_.view().ready){
        stop_raw();return false;
    }
    return true;
}
void CandidateApplication::stop_raw() noexcept {
    modes_.stop();
    service_.stop();
}
bool CandidateApplication::open_existing(std::string_view partition,std::string_view name_space,
    AuthKey root,AuthKey scope,CheckpointAnchorPort anchor) noexcept {
    if(busy_||closed_)return false;
    Busy busy(busy_);
    return service_.open_existing(partition,name_space,root,scope,anchor);
}
std::optional<std::uint64_t> CandidateApplication::generation() noexcept {
    if(busy_||closed_)return {};
    Busy busy(busy_);return service_.generation();
}
bool CandidateApplication::install_package(std::span<std::uint8_t const> package,std::uint64_t expected,bool approval) noexcept {
    if(busy_||closed_)return false;
    Busy busy(busy_);return service_.install_package(package,expected,approval);
}
bool CandidateApplication::revoke(std::uint64_t expected,bool approval) noexcept {
    if(busy_||closed_)return false;
    Busy busy(busy_);return service_.revoke(expected,approval);
}
bool CandidateApplication::start(NetworkStatusPort network,NetworkTick ttl,NetworkTick expiry,
    AuthKey client_seed,AuthKey server_seed,EntropyAuthorityPort entropy) noexcept {
    WipeSeeds wipe{client_seed,server_seed};
    if(busy_||closed_)return false;
    Busy busy(busy_);
    if(service_.running()||!refresh())return false;
    return service_.start(network,status_.port(),modes_,ttl,expiry,client_seed,server_seed,entropy);
}
bool CandidateApplication::begin_for(ApiOperation operation,std::uint64_t generation,NetworkTick duration,bool approval) noexcept {
    if(busy_||closed_)return false;
    Busy busy(busy_);
    if(!service_.running()||service_.active()||!approval||!refresh())return false;
    return service_.begin_for(operation,generation,duration,approval);
}
ChallengeTcpResult CandidateApplication::step() noexcept {
    if(busy_||closed_)return {};
    Busy busy(busy_);
    if(!service_.active()||!refresh())return {};
    return service_.step();
}
bool CandidateApplication::poll_idle() noexcept {
    if(busy_||closed_)return false;
    Busy busy(busy_);
    return service_.running()&&!service_.active()&&refresh()&&service_.poll_idle();
}
void CandidateApplication::stop() noexcept {
    if(busy_||closed_)return;
    Busy busy(busy_);stop_raw();
}
void CandidateApplication::close() noexcept {
    if(busy_||closed_)return;
    Busy busy(busy_);closed_=true;stop_raw();service_.close();
}
}
#endif
