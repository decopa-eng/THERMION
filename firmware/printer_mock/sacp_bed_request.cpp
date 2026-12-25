#include "sacp_bed_request.hpp"
#include <limits>

namespace thm::printer_mock {
void BedRequestOwner::retire() noexcept {
    scope_.reset();pending_.reset();route_={};deadline_=0;last_sequence_=0;
}
bool BedRequestOwner::advance(std::uint64_t now) noexcept {
    if(has_time_&&now<last_now_){retire();return false;}
    last_now_=now;has_time_=true;
    if(pending_&&now>=deadline_){retire();return false;}
    return true;
}
bool BedRequestOwner::begin(BedScope const& scope,BedRoute const& route,std::uint64_t now) noexcept {
    if(scope_||scope.session.generation<=generation_floor_||
       route.qualified!=Evidence::verified||route.local>2||route.remote>2||
       route.local==route.remote)return false;
    // Reuse decoder scope validation, with an intentionally empty body.
    if(decode_bed(scope,{scope.session,Evidence::verified,Evidence::verified,0},{}).result
       !=BedResult::malformed)return false;
    if(!advance(now))return false;
    scope_=scope;route_=route;generation_floor_=scope.session.generation;return true;
}
BedRequestStatus BedRequestOwner::poll(Session const& s,std::uint64_t now) noexcept {
    if(!scope_||s!=scope_->session)return BedRequestStatus::ignored;
    if(!advance(now))return BedRequestStatus::retired;
    return pending_?BedRequestStatus::pending:BedRequestStatus::idle;
}
bool BedRequestOwner::expect(Session const& s,std::uint16_t sequence,
                             std::uint64_t now,std::uint64_t timeout) noexcept {
    if(poll(s,now)!=BedRequestStatus::idle||!sequence||sequence<=last_sequence_||
       !timeout||timeout>std::numeric_limits<std::uint64_t>::max()-now)return false;
    pending_=sequence;last_sequence_=sequence;deadline_=now+timeout;return true;
}
BedDelivery BedRequestOwner::receive(Session const& s,std::span<std::uint8_t const> raw,
                                     std::uint64_t now) noexcept {
    auto const state=poll(s,now);
    if(state!=BedRequestStatus::pending)return {state,{}};
    auto const frame=inspect_sacp(raw);
    if(frame.status!=SacpFrameStatus::decoded||!frame.header){
        retire();return {BedRequestStatus::retired,{}};
    }
    auto const& h=*frame.header;
    if(h.attribute!=SacpAttribute::acknowledgement||h.receiver!=route_.local||
       h.sender!=route_.remote||h.command_set!=route_.command_set||
       h.command_id!=route_.command_id||h.sequence!=*pending_||!h.payload_size){
        retire();return {BedRequestStatus::retired,{}};
    }
    // The payload follows the 13-byte header. First byte is the result.
    auto const payload=raw.subspan(13,h.payload_size);
    auto const observation=decode_bed(*scope_,{s,Evidence::verified,Evidence::verified,payload[0]},
                                      payload.subspan(1));
    if(observation.result!=BedResult::decoded){
        auto const status=observation.result==BedResult::remote_error?
            BedRequestStatus::remote_error:BedRequestStatus::retired;
        retire();return {status,{}};
    }
    pending_.reset();deadline_=0;
    return {BedRequestStatus::observed,observation};
}
}
