#include "thm/mock_mqtt.hpp"
#include <algorithm>
#include <limits>
namespace thm {
MockMqtt::MockMqtt(MqttPolicy p) noexcept : policy_(p) {
    if(!p.lifetime||!p.maximum_sessions||!p.maximum_messages||!p.expected_peer) retire(true);
}
void MockMqtt::clear_payloads() noexcept {
    queue_={};head_=0;count_=0;inflight_=false;acked_=false;
    incoming_={};received_=0;assembling_=false;complete_=false;
}
void MockMqtt::retire(bool terminal) noexcept {
    terminal_=terminal_||terminal;
    clear_payloads();deadline_.reset();
    phase_=owned_?MqttPhase::retiring:(terminal_?MqttPhase::faulted:MqttPhase::idle);
}
bool MockMqtt::refresh(std::optional<std::uint64_t> link,Tick t) noexcept {
    if(terminal_) return false;
    if(now_&&t<*now_) {link_valid_=false;retire(true);return false;}
    now_=t;
    if(!link||!*link||*link<highest_link_||(*link==highest_link_&&!link_valid_)) {
        link_valid_=false;if(owned_)retire();return false;
    }
    if(*link>highest_link_) {
        highest_link_=*link;link_valid_=true;if(owned_)retire();
    }
    if(deadline_&&t>=*deadline_)retire();
    return true;
}
MqttResult MockMqtt::correlate(MqttSessionId id,std::optional<std::uint64_t> link,Tick t,bool ready_only) noexcept {
    auto const active=owned_&&phase_!=MqttPhase::retiring;
    auto const valid=refresh(link,t);
    if(active&&phase_==MqttPhase::retiring)return MqttResult::retired;
    if(!valid)return MqttResult::unavailable;
    if(!owned_||phase_==MqttPhase::retiring||id!=*owned_)return MqttResult::ignored;
    if(ready_only&&phase_!=MqttPhase::ready)return MqttResult::rejected;
    return MqttResult::accepted;
}
MqttResult MockMqtt::begin(std::optional<std::uint64_t> link,Tick t) noexcept {
    if(!refresh(link,t))return MqttResult::unavailable;
    if(owned_)return MqttResult::rejected;
    if(sessions_>=policy_.maximum_sessions||policy_.lifetime>std::numeric_limits<Tick>::max()-t) {
        retire(true);return MqttResult::unavailable;
    }
    ++sessions_;owned_=MqttSessionId{highest_link_,sessions_};messages_=0;inbound_high_=0;
    deadline_=t+policy_.lifetime;phase_=MqttPhase::connecting;return MqttResult::accepted;
}
MqttResult MockMqtt::step(MqttSessionId id,MqttStep s,std::uint32_t peer,std::optional<std::uint64_t> link,Tick t) noexcept {
    auto r=correlate(id,link,t,false);if(r!=MqttResult::accepted)return r;
    if(s==MqttStep::connected&&phase_==MqttPhase::connecting&&!peer)phase_=MqttPhase::connected;
    else if(s==MqttStep::peer_verified&&phase_==MqttPhase::connected&&peer==policy_.expected_peer)phase_=MqttPhase::peer_verified;
    else if(s==MqttStep::ready&&phase_==MqttPhase::peer_verified&&!peer)phase_=MqttPhase::ready;
    else {retire();return MqttResult::retired;}
    return MqttResult::accepted;
}
MqttResult MockMqtt::enqueue(MqttSessionId id,std::span<std::uint8_t const> body,std::optional<std::uint64_t> link,Tick t) noexcept {
    auto r=correlate(id,link,t,true);if(r!=MqttResult::accepted)return r;
    if(body.size()>mqtt_mock_capacity||messages_>=policy_.maximum_messages)return MqttResult::rejected;
    if(count_==queue_.size())return MqttResult::full;
    auto& slot=queue_[(head_+count_)%queue_.size()];
    // Free slots are initialized at construction and cleared on delivery or
    // retirement. Preserve zero tails without clearing the same slot twice.
    slot.sequence=++messages_;slot.size=static_cast<std::uint8_t>(body.size());
    if(!body.empty())std::copy(body.begin(),body.end(),slot.bytes.begin());
    ++count_;
    return MqttResult::accepted;
}
std::optional<MqttPayload> MockMqtt::dispatch(MqttSessionId id,std::optional<std::uint64_t> link,Tick t) noexcept {
    if(correlate(id,link,t,true)!=MqttResult::accepted||!count_||inflight_)return std::nullopt;
    inflight_=true;
    auto const& slot=queue_[head_];
    return std::optional<MqttPayload>{std::in_place,MqttMessageId{id,slot.sequence},slot.bytes,static_cast<std::size_t>(slot.size)};
}
MqttResult MockMqtt::acknowledge(MqttMessageId id,std::optional<std::uint64_t> link,Tick t) noexcept {
    auto r=correlate(id.session,link,t,true);if(r!=MqttResult::accepted)return r;
    if(!count_||!inflight_||queue_[head_].sequence!=id.sequence||acked_)return MqttResult::ignored;
    acked_=true;return MqttResult::accepted;
}
std::optional<MqttMessageId> MockMqtt::take_delivery(MqttSessionId id,std::optional<std::uint64_t> link,Tick t) noexcept {
    if(correlate(id,link,t,true)!=MqttResult::accepted||!count_||!acked_)return std::nullopt;
    auto const result=MqttMessageId{id,queue_[head_].sequence};
    queue_[head_]={};head_=(head_+1)%queue_.size();--count_;inflight_=false;acked_=false;
    return result;
}
MqttResult MockMqtt::inbound_begin(MqttMessageId id,std::size_t size,std::optional<std::uint64_t> link,Tick t) noexcept {
    auto r=correlate(id.session,link,t,true);if(r!=MqttResult::accepted)return r;
    if(!id.sequence){retire();return MqttResult::retired;}
    if(id.sequence<inbound_high_)return MqttResult::ignored;
    if(id.sequence==inbound_high_) {
        // A duplicate active header is harmless only if its length agrees.
        // Completed-and-consumed identities remain retired.
        if((assembling_||complete_)&&size!=incoming_.size) {
            retire();return MqttResult::retired;
        }
        return MqttResult::ignored;
    }
    if(assembling_||complete_)return MqttResult::full;
    if(size>mqtt_mock_capacity||id.sequence>policy_.maximum_messages)return MqttResult::rejected;
    // Synthetic producer sequence is contiguous; lost or skipped input retires.
    if(id.sequence-inbound_high_!=1){retire();return MqttResult::retired;}
    // Inactive inbound storage is cleared at construction, take or retirement.
    inbound_high_=id.sequence;
    incoming_.sequence=static_cast<std::uint32_t>(id.sequence);
    incoming_.size=static_cast<std::uint8_t>(size);
    received_=0;assembling_=true;return MqttResult::accepted;
}
MqttResult MockMqtt::inbound_append(MqttMessageId id,std::size_t offset,std::span<std::uint8_t const> body,std::optional<std::uint64_t> link,Tick t) noexcept {
    auto r=correlate(id.session,link,t,true);if(r!=MqttResult::accepted)return r;
    if(!id.sequence){retire();return MqttResult::retired;}
    if(id.sequence<inbound_high_||(!assembling_&&!complete_&&id.sequence==inbound_high_))return MqttResult::ignored;
    if(!assembling_||id.sequence!=incoming_.sequence||offset!=received_||body.empty()||
       received_>incoming_.size||body.size()>incoming_.size-received_) {retire();return MqttResult::retired;}
    std::copy(body.begin(),body.end(),incoming_.bytes.data()+received_);
    received_+=body.size();return MqttResult::accepted;
}
MqttResult MockMqtt::inbound_complete(MqttMessageId id,std::optional<std::uint64_t> link,Tick t) noexcept {
    auto r=correlate(id.session,link,t,true);if(r!=MqttResult::accepted)return r;
    if(!id.sequence){retire();return MqttResult::retired;}
    if(id.sequence<inbound_high_||(!assembling_&&!complete_&&id.sequence==inbound_high_))return MqttResult::ignored;
    if(!assembling_||id.sequence!=incoming_.sequence||received_!=incoming_.size){retire();return MqttResult::retired;}
    assembling_=false;complete_=true;return MqttResult::accepted;
}
std::optional<MqttPayload> MockMqtt::take_inbound(MqttSessionId id,std::optional<std::uint64_t> link,Tick t) noexcept {
    std::optional<MqttPayload> result;
    if(correlate(id,link,t,true)==MqttResult::accepted&&complete_){
        result.emplace(MqttMessageId{id,incoming_.sequence},incoming_.bytes,static_cast<std::size_t>(incoming_.size));
        incoming_={};received_=0;complete_=false;
    }
    return result;
}
MqttView MockMqtt::observe(std::optional<std::uint64_t> link,Tick t) noexcept {
    (void)refresh(link,t);
    return {phase_,owned_,deadline_,owned_.has_value(),count_,inflight_,acked_,assembling_,complete_};
}
void MockMqtt::cancel() noexcept {retire();}
MqttResult MockMqtt::cleanup_complete(MqttSessionId id,std::optional<std::uint64_t> link,Tick t) noexcept {
    auto const matching=owned_&&phase_==MqttPhase::retiring&&id==*owned_;
    (void)refresh(link,t);if(!matching)return MqttResult::ignored;
    owned_.reset();retire();return MqttResult::accepted;
}
}
