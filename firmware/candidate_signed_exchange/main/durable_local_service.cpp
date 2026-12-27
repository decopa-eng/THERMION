#include "durable_local_service.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
#include "platform_clock.hpp"
#include <sodium.h>
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy{bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
struct WipeSeeds {
    AuthKey& client;AuthKey& server;
    ~WipeSeeds(){sodium_memzero(client.data(),client.size());sodium_memzero(server.data(),server.size());}
};
}
DurableLocalService::~DurableLocalService(){close();}
void DurableLocalService::stop_raw() noexcept {
    if(runtime_){runtime_->stop();runtime_.reset();}
}
bool DurableLocalService::open_existing(std::string_view partition,std::string_view name_space,
    AuthKey root,AuthKey scope,CheckpointAnchorPort anchor) noexcept {
    if(busy_||runtime_)return false;
    Busy busy(busy_);
    return authority_.open_existing(partition,name_space,root,scope,anchor,platform_monotonic_tick());
}
std::optional<std::uint64_t> DurableLocalService::generation() noexcept {
    if(busy_)return {};
    Busy busy(busy_);
    auto result=authority_.checkpoint_generation(platform_monotonic_tick());
    if(!result){stop_raw();authority_.close();}
    return result;
}
bool DurableLocalService::install_package(std::span<std::uint8_t const> package,std::uint64_t expected,
    bool local_approval) noexcept {
    if(busy_||runtime_||!local_approval)return false;
    Busy busy(busy_);
    auto* owner=authority_.authority();
    if(!owner)return false;
    auto now=platform_monotonic_tick();
    if(!now){authority_.close();return false;}
    const bool result=owner->install_package(package,expected,now,local_approval);
    if(!authority_.authority())authority_.close();
    return result;
}
bool DurableLocalService::revoke(std::uint64_t expected,bool local_approval) noexcept {
    if(busy_||runtime_||!local_approval)return false;
    Busy busy(busy_);
    auto* owner=authority_.authority();
    if(!owner)return false;
    auto now=platform_monotonic_tick();
    if(!now){authority_.close();return false;}
    const bool result=owner->revoke(expected,now,local_approval);
    if(!authority_.authority())authority_.close();
    return result;
}
bool DurableLocalService::start(NetworkStatusPort network,ApiStatusPort status,thm::MockModes& modes,
    NetworkTick ttl,NetworkTick expiry,AuthKey client_seed,AuthKey server_seed,EntropyAuthorityPort entropy) noexcept {
    WipeSeeds wipe{client_seed,server_seed};
    if(busy_||runtime_||!ttl)return false;
    Busy busy(busy_);
    // Snapshots are already by value; no seed reference is retained.
    if(!authority_.checkpoint_generation(platform_monotonic_tick())){authority_.close();return false;}
    auto* owner=authority_.authority();
    if(!owner||!owner->current())return false;
    runtime_.emplace(*owner,network,status,modes,ttl,client_seed,server_seed,entropy);
    if(!runtime_->open_until(expiry)){stop_raw();return false;}
    return true;
}
bool DurableLocalService::begin_for(ApiOperation operation,std::uint64_t mode_generation,
    NetworkTick duration,bool local_approval) noexcept {
    if(busy_||!runtime_)return false;
    Busy busy(busy_);
    const bool result=runtime_->begin_for(operation,mode_generation,duration,local_approval);
    if(!runtime_->running())stop_raw();
    return result;
}
ChallengeTcpResult DurableLocalService::step() noexcept {
    if(busy_||!runtime_)return {};
    Busy busy(busy_);
    auto result=runtime_->step();
    if(!runtime_->running())stop_raw();
    return result;
}
bool DurableLocalService::poll_idle() noexcept {
    if(busy_||!runtime_)return false;
    Busy busy(busy_);
    const bool result=runtime_->poll_idle();
    if(!runtime_->running())stop_raw();
    return result;
}
void DurableLocalService::stop() noexcept {
    if(busy_)return;
    Busy busy(busy_);stop_raw();
}
void DurableLocalService::close() noexcept {
    if(busy_)return;
    Busy busy(busy_);stop_raw();authority_.close();
}
}
#endif
