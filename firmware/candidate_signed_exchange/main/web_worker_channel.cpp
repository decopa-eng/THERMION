#include "web_worker_channel.hpp"
namespace thm::qualification {
std::optional<std::uint64_t> WebWorkerChannel::submit(WebWorkerOp op,std::uint64_t scope,
        std::uint64_t now,std::uint64_t cutoff,std::size_t count,
        std::span<std::uint8_t const> payload) noexcept {
        if(stop_state()!=WebWorkerStop::running||slot_.load(std::memory_order_acquire)!=Slot::idle||
           now>=cutoff||high_water_==std::numeric_limits<std::uint64_t>::max()||
           count>web_worker_capacity)return {};
        switch(op){
            case WebWorkerOp::open:case WebWorkerOp::accept:
                if(scope||count||!payload.empty())return {};
                break;
            case WebWorkerOp::release:
                if(!scope||count||!payload.empty())return {};
                break;
            case WebWorkerOp::read:
                if(!scope||!count||!payload.empty())return {};
                break;
            case WebWorkerOp::write:
                if(!scope||!count||payload.size()!=count)return {};
                break;
            default:return {};
        }
        // Populate the existing slot, not a 512-byte aggregate temporary.
        command_.op=op;command_.ticket=++high_water_;command_.scope=scope;
        command_.submitted=now;command_.cutoff=cutoff;command_.size=count;
        command_.bytes.fill(0);
        for(std::size_t i=0;i<payload.size();++i)command_.bytes[i]=payload[i];
        slot_.store(Slot::queued,std::memory_order_release);
        return high_water_;
    }
bool WebWorkerChannel::claim_slot() noexcept {
        if(slot_.load(std::memory_order_acquire)!=Slot::queued)return false;
        slot_.store(Slot::working,std::memory_order_relaxed);
        return true;
    }
bool WebWorkerChannel::claim(WebWorkerCommand& out) noexcept {
        if(!claim_slot())return false;
        out=command_;
        return true;
    }
bool WebWorkerChannel::complete(WebWorkerResult const& r) noexcept {
        if(slot_.load(std::memory_order_relaxed)!=Slot::working)return false;
        // Publish terminal quarantine independently of the owner STOP word.
        // A concurrent request_stop cannot overwrite this disposition. The
        // worker must still dispose of its resources; no release is claimed.
        const auto reject=[&]() noexcept {
            slot_.store(Slot::quarantined,std::memory_order_release);
            return false;
        };
        if(r.ticket!=command_.ticket||r.size>command_.size)return reject();
        switch(r.outcome){
            case WebWorkerOutcome::accepted:
                switch(command_.op){
                    case WebWorkerOp::open:if(r.scope||!r.port||r.size)return reject();break;
                    case WebWorkerOp::accept:if(!r.scope||r.port||r.size)return reject();break;
                    case WebWorkerOp::read:case WebWorkerOp::write:
                        if(r.scope!=command_.scope||r.port||!r.size)return reject();
                        break;
                    default:return reject();
                }break;
            case WebWorkerOutcome::released:
                if(command_.op!=WebWorkerOp::release||r.scope!=command_.scope||r.port||r.size)return reject();
                break;
            case WebWorkerOutcome::eof:
                if(command_.op!=WebWorkerOp::read||r.scope!=command_.scope||r.port||r.size)return reject();
                break;
            case WebWorkerOutcome::would_block:
                if(command_.op!=WebWorkerOp::accept&&command_.op!=WebWorkerOp::read&&command_.op!=WebWorkerOp::write)return reject();
                [[fallthrough]];
            case WebWorkerOutcome::refused:case WebWorkerOutcome::uncertain:
                if(r.scope!=command_.scope||r.port||r.size)return reject();
                break;
            default:return reject();
        }
        // The private worker produces directly into the already-owned slot.
        // Public copy-based producers still undergo the same validation.
        if(&r!=&result_)result_=r;
        slot_.store(Slot::done,std::memory_order_release);
        return true;
    }
bool WebWorkerChannel::completion_ready(std::uint64_t ticket) const noexcept {
    return slot_.load(std::memory_order_acquire)==Slot::done&&ticket==result_.ticket;
}
bool WebWorkerChannel::completion_rejected(std::uint64_t ticket) const noexcept {
    return slot_.load(std::memory_order_acquire)==Slot::quarantined&&ticket==command_.ticket;
}
bool WebWorkerChannel::take(std::uint64_t ticket,
        std::optional<std::uint64_t> now,WebWorkerObservation& out) noexcept {
        if(slot_.load(std::memory_order_acquire)!=Slot::done||ticket!=result_.ticket)return false;
        out.result=result_;
        out.current=result_.worker_current&&result_.outcome!=WebWorkerOutcome::uncertain&&
            stop_state()==WebWorkerStop::running&&now&&
            *now>=command_.submitted&&*now<command_.cutoff;
        // A late/missing/reversed clock or ambiguous operation permanently
        // retires this domain; no retry or slot reuse can mask wire effects.
        if(!out.current)request_stop();
        slot_.store(Slot::idle,std::memory_order_release);
        return true;
    }
bool WebWorkerChannel::retire_worker(bool released) noexcept {
        const auto slot=slot_.load(std::memory_order_acquire);
        if(slot==Slot::queued||slot==Slot::working||slot==Slot::quarantined||
           terminal_.load(std::memory_order_relaxed)!=WebWorkerStop::running)return false;
        terminal_.store(released?WebWorkerStop::released:WebWorkerStop::uncertain,
            std::memory_order_release);
        return true;
    }
bool WebWorkerChannel::acknowledge_stop(bool released) noexcept {
        if(stop_state()!=WebWorkerStop::requested)return false;
        return retire_worker(released);
    }
void WebWorkerChannel::request_stop() noexcept {
    if(stop_state()==WebWorkerStop::running)
        stop_.store(WebWorkerStop::requested,std::memory_order_release);
}
WebWorkerStop WebWorkerChannel::stop_state() const noexcept {
    if(slot_.load(std::memory_order_acquire)==Slot::quarantined)return WebWorkerStop::uncertain;
    const auto terminal=terminal_.load(std::memory_order_acquire);
    return terminal==WebWorkerStop::running?stop_.load(std::memory_order_acquire):terminal;
}
}
