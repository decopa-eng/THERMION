#include "thm/api_wire.hpp"
namespace thm::candidate {
std::optional<SessionPayload> ApiWireInput::read(SessionToken t,std::optional<NetworkTick> now) noexcept {
    auto p=input_.read(t,now);if(!p)return {};
    switch(lane_){
    case TransportLane::http:return decode_http_api(*p);
    case TransportLane::mqtt:return decode_mqtt_api(*p);
    case TransportLane::websocket:return decode_websocket_api(*p);
    }
    return {};
}
SessionReadPort ApiWireInput::port() & noexcept {
    return {this,[](void* p,SessionToken t,std::optional<NetworkTick> now) noexcept{return static_cast<ApiWireInput*>(p)->read(t,now);}};
}
}
