#include "thm/remote_stop_owner.hpp"
namespace thm::candidate {
bool RemoteStopOwner::submit(ApiRequest const& r,std::optional<NetworkTick> now) noexcept {
    if(terminal_||!now||(last_now_&&*now<*last_now_)){terminal_=true;return false;}
    last_now_=now;
    if(!valid_api_request(r,now,ttl_)||r.operation!=ApiOperation::stop||
       addressed_identity(network_.current(now),now)!=r.token.network||!grants_.authorized(r,*now))return false;
    // Recheck network after the trusted grant callback. STOP rotates the actual
    // mode generation, retiring the exact authorized request even across lanes.
    auto v=modes_.view();
    if(v.terminal||v.generation!=r.mode_generation||addressed_identity(network_.current(now),now)!=r.token.network)return false;
    modes_.stop();return modes_.view().stop_asserted();
}
RemoteStopPort RemoteStopOwner::port() & noexcept {
    return {this,[](void* p,ApiRequest const& r,std::optional<NetworkTick> now) noexcept{return static_cast<RemoteStopOwner*>(p)->submit(r,now);}};
}
}
