#pragma once
#include "web_preview_request.hpp"
#include "web_worker_channel.hpp"
#include "web_transfer.hpp"
#include "web_wire.hpp"
#include <algorithm>
#include <limits>
namespace thm::qualification {
// One isolated listener, at most one live peer. Port implements the owner
// side of WebWorkerChannel. No direct SDK or socket call, no blocking, no
// retained worker payload. One submit OR one take per turn. Caller owns the
// clock/admission observation and must refresh it at every turn. The port
// and this object must outlive all outstanding work; this is one-shot.
enum class AsyncPreviewTicketDisposition : std::uint8_t { none, pending, rejected, drained };
enum class AsyncPreviewState : std::uint8_t {
    opening, accepting, reading, headers, body, releasing, stopped
};
template<class Port> class AsyncWebPreview final {
    Port& port_;
    AsyncPreviewState state_{AsyncPreviewState::opening};
    std::uint64_t last_,listener_cutoff_,life_,idle_;
    std::uint64_t peer_start_{},progress_{},scope_{},high_scope_{},accept_start_{},command_start_{};
    std::optional<std::uint64_t> pending_{};
    AsyncPreviewTicketDisposition terminal_ticket_{};
    WebWorkerObservation observation_{};
    std::array<char,web_preview_request_limit+1> request_{};
    std::size_t request_size_{};
    std::array<char,web_wire_scratch_capacity> header_{};
    std::size_t header_size_{},header_offset_{},sent_{},completed_{};
    std::optional<WebPreviewPlan> plan_{};
    std::optional<WebPreviewTransfer> transfer_{};
    std::uint32_t offer_ticket_{};
    std::uint16_t listener_port_{};
    static std::uint64_t deadline(std::uint64_t start,std::uint64_t interval) noexcept {
        return interval>std::numeric_limits<std::uint64_t>::max()-start?0:start+interval;
    }
    std::uint64_t cutoff() const noexcept {
        if(!scope_)return listener_cutoff_;
        const auto life=deadline(peer_start_,life_),idle=deadline(progress_,idle_);
        return std::min({listener_cutoff_,life,idle});
    }
    void stop_now() noexcept {
        state_=AsyncPreviewState::stopped;listener_port_=0;
        if(transfer_)transfer_->cancel();
        port_.request_stop();
    }
    void issue(WebWorkerOp op,std::uint64_t now,std::size_t count=0,
               std::span<std::uint8_t const> bytes={}) noexcept {
        command_start_=now;
        pending_=port_.submit(op,scope_,now,cutoff(),count,bytes);
        if(!pending_)stop_now();
    }
    void finish_request() noexcept {
        const auto p=request_plan({request_.data(),request_size_});
        if(!p||p->status()!=200){state_=AsyncPreviewState::releasing;return;}
        plan_=*p; header_size_=write_web_preview_header(*p,header_);
        if(!header_size_){stop_now();return;}
        state_=AsyncPreviewState::headers;
    }
    void consume(std::uint64_t now) noexcept {
        const auto& r=observation_.result;
        if(!observation_.current){stop_now();return;}
        const bool accepted=r.outcome==WebWorkerOutcome::accepted;
        const bool blocked=r.outcome==WebWorkerOutcome::would_block;
        switch(state_){
        case AsyncPreviewState::opening:
            if(!accepted||!r.port){stop_now();break;}
            listener_port_=r.port;state_=AsyncPreviewState::accepting;break;
        case AsyncPreviewState::accepting:
            if(blocked)break;
            if(!accepted||r.scope<=high_scope_){stop_now();break;}
            high_scope_=scope_=r.scope;peer_start_=progress_=accept_start_;
            request_size_=header_size_=header_offset_=sent_=0;
            transfer_.reset();plan_.reset();
            if(now>=cutoff()){stop_now();break;}
            state_=AsyncPreviewState::reading;break;
        case AsyncPreviewState::reading:
            if(blocked)break;
            if(r.outcome==WebWorkerOutcome::eof){finish_request();break;}
            if(!accepted||r.size>request_.size()-request_size_){stop_now();break;}
            for(std::size_t i=0;i<r.size;++i)request_[request_size_++]=static_cast<char>(r.bytes[i]);
            if(request_size_>web_preview_request_limit||
               !request_prefix_valid({request_.data(),request_size_},web_preview_request_limit-request_size_)){
                state_=AsyncPreviewState::releasing;break;
            }
            if(std::string_view(request_.data(),request_size_).ends_with("\r\n\r\n")){
                auto p=request_plan({request_.data(),request_size_});
                if(!p||p->status()!=200)state_=AsyncPreviewState::releasing;
            }
            break;
        case AsyncPreviewState::headers:
            if(blocked)break;
            if(!accepted||r.size>header_size_-header_offset_){stop_now();break;}
            header_offset_+=r.size;
            if(header_offset_==header_size_){
                transfer_.emplace(*plan_,WebHeaderCommit::confirmed,WebAdmission::admitted);
                state_=transfer_->phase()==WebTransferPhase::complete?AsyncPreviewState::releasing:AsyncPreviewState::body;
            }
            break;
        case AsyncPreviewState::body:
            if(!accepted&&!blocked){stop_now();break;}
            if(!transfer_->acknowledge(WebAdmission::admitted,offer_ticket_,r.size)){stop_now();break;}
            if(r.size){sent_+=r.size;progress_=command_start_;}
            if(transfer_->phase()==WebTransferPhase::complete)state_=AsyncPreviewState::releasing;
            break;
        case AsyncPreviewState::releasing:
            if(r.outcome!=WebWorkerOutcome::released){stop_now();break;}
            if(transfer_&&transfer_->phase()==WebTransferPhase::complete)++completed_;
            scope_=0;state_=AsyncPreviewState::accepting;break;
        default:stop_now();break;
        }
    }
public:
    AsyncWebPreview(Port& port,std::uint64_t start,std::uint64_t listener_lifetime,
                    std::uint64_t peer_lifetime,std::uint64_t peer_idle) noexcept:
        port_(port),last_(start),listener_cutoff_(deadline(start,listener_lifetime)),
        life_(peer_lifetime),idle_(peer_idle) {
        if(!listener_lifetime||!life_||!idle_||!listener_cutoff_)stop_now();
    }
    AsyncWebPreview(AsyncWebPreview const&)=delete;
    AsyncWebPreview& operator=(AsyncWebPreview const&)=delete;
    ~AsyncWebPreview() noexcept {stop_now();}
    [[nodiscard]] AsyncPreviewState state() const noexcept {return state_;}
    [[nodiscard]] std::uint16_t port() const noexcept {return listener_port_;}
    [[nodiscard]] std::size_t completed() const noexcept {return completed_;}
    [[nodiscard]] std::size_t acknowledged() const noexcept {return sent_;}
    [[nodiscard]] bool pending() const noexcept {return pending_.has_value();}
    // True only for this preview's outstanding ticket, even after STOP.
    // Do not credit or discard it here; turn() owns all observations.
    [[nodiscard]] bool completion_ready() const noexcept {
        return pending_&&port_.completion_ready(*pending_);
    }
    // A separate exact terminal hint, not a published completion.
    [[nodiscard]] bool completion_rejected() const noexcept {
        return pending_&&port_.completion_rejected(*pending_);
    }
    // Pure scheduling hint. It cannot submit, consume or grant admission.
    [[nodiscard]] std::optional<std::uint64_t> wake_cutoff() const noexcept {
        if(state_==AsyncPreviewState::stopped)return {};
        return cutoff();
    }
    // Serialized owner only; no ticket ID, payload, result consumption or
    // admission. A published but unconsumed exact result is still pending.
    [[nodiscard]] AsyncPreviewTicketDisposition terminal_ticket() const noexcept {
        if(state_!=AsyncPreviewState::stopped)return AsyncPreviewTicketDisposition::none;
        if(pending_)return completion_rejected()?AsyncPreviewTicketDisposition::rejected:
            AsyncPreviewTicketDisposition::pending;
        return terminal_ticket_;
    }
    [[nodiscard]] WebWorkerStop cleanup() const noexcept {return port_.stop_state();}
    void stop() noexcept {stop_now();}
    // Boot-only admission before the SDK task has entered. This checks
    // the original preview epoch without treating a dormant port as live.
    // It cannot extend listener lifetime or submit a command.
    [[nodiscard]] bool prepare_launch(std::optional<std::uint64_t> now,
                                      std::uint64_t launch_cutoff,WebAdmission admission) noexcept {
        if(state_!=AsyncPreviewState::opening||pending_||!now||*now<last_||
           *now>=launch_cutoff||launch_cutoff>listener_cutoff_||admission!=WebAdmission::admitted){
            stop_now();return false;
        }
        last_=*now;return true;
    }
    // Priority owner turns may inspect expiry and revocation without
    // advancing the command slot or issuing network work.
    [[nodiscard]] bool observe_boundary(std::optional<std::uint64_t> now,
                                         WebAdmission admission) noexcept {
        if(state_==AsyncPreviewState::stopped)return false;
        if(!now||*now<last_||*now>=cutoff()||admission!=WebAdmission::admitted||
           port_.stop_state()!=WebWorkerStop::running){stop_now();return false;}
        last_=*now;return true;
    }
    void turn(std::optional<std::uint64_t> now,WebAdmission admission) noexcept {
        if(state_==AsyncPreviewState::stopped){
            // Drain exact diagnostic only; never consume it as fresh work.
            if(pending_){
                if(port_.take(*pending_,now,observation_)){
                    terminal_ticket_=AsyncPreviewTicketDisposition::drained;pending_.reset();
                }else if(port_.completion_rejected(*pending_)){
                    terminal_ticket_=AsyncPreviewTicketDisposition::rejected;pending_.reset();
                }
            }
            return;
        }
        if(!observe_boundary(now,admission))return;
        if(pending_){
            if(port_.take(*pending_,now,observation_)){pending_.reset();consume(*now);}
            return;
        }
        switch(state_){
        case AsyncPreviewState::opening:issue(WebWorkerOp::open,*now);break;
        case AsyncPreviewState::accepting:accept_start_=*now;issue(WebWorkerOp::accept,*now);break;
        case AsyncPreviewState::reading:issue(WebWorkerOp::read,*now,request_.size()-request_size_);break;
        case AsyncPreviewState::headers:{
            auto bytes=std::span(header_).subspan(header_offset_,header_size_-header_offset_);
            issue(WebWorkerOp::write,*now,bytes.size(),{reinterpret_cast<std::uint8_t const*>(bytes.data()),bytes.size()});break;
        }
        case AsyncPreviewState::body:{
            auto offer=transfer_->offer(WebAdmission::admitted,web_worker_capacity);
            if(offer.bytes.empty()){stop_now();break;}
            offer_ticket_=offer.ticket;issue(WebWorkerOp::write,*now,offer.bytes.size(),offer.bytes);break;
        }
        case AsyncPreviewState::releasing:issue(WebWorkerOp::release,*now);break;
        default:stop_now();break;
        }
    }
};
}
