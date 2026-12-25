#include "web_transfer.hpp"
#include <limits>
namespace thm {
WebPreviewTransfer::WebPreviewTransfer(WebPreviewPlan const& plan,WebHeaderCommit headers,
                                       WebAdmission admission) noexcept : plan_(plan) {
    if(admission!=WebAdmission::admitted){phase_=WebTransferPhase::cancelled;return;}
    if(headers!=WebHeaderCommit::confirmed)return;
    phase_=plan_.send_body()?WebTransferPhase::ready:WebTransferPhase::complete;
}
bool WebPreviewTransfer::active() const noexcept {
    return phase_==WebTransferPhase::ready||phase_==WebTransferPhase::offered;
}
bool WebPreviewTransfer::admit(WebAdmission admission) noexcept {
    if(!active())return false;
    if(admission!=WebAdmission::admitted){cancel();return false;}
    return true;
}
void WebPreviewTransfer::fault() noexcept {
    pending_=0;phase_=WebTransferPhase::faulted;
}
void WebPreviewTransfer::cancel() noexcept {
    if(active()){pending_=0;phase_=WebTransferPhase::cancelled;}
}
WebTransferOffer WebPreviewTransfer::offer(WebAdmission admission,std::size_t requested) noexcept {
    if(!admit(admission))return {};
    if(phase_!=WebTransferPhase::ready){fault();return {};}
    if(!requested)return {};
    if(ticket_==std::numeric_limits<std::uint32_t>::max()){fault();return {};}
    auto const bytes=plan_.chunk(offset_,requested);
    if(bytes.empty()){fault();return {};}
    pending_=bytes.size();++ticket_;phase_=WebTransferPhase::offered;
    return {ticket_,bytes};
}
bool WebPreviewTransfer::acknowledge(WebAdmission admission,std::uint32_t ticket,
                                    std::size_t written) noexcept {
    if(!admit(admission))return false;
    if(phase_!=WebTransferPhase::offered||ticket!=ticket_||written>pending_){
        fault();return false;
    }
    // The immutable representation length cannot change within this response.
    // Resolve it once; keep subtraction guarded and all original checks.
    auto const length=plan_.content_length();
    if(offset_>length||written>length-offset_){
        fault();return false;
    }
    offset_+=written;pending_=0;
    phase_=offset_==length?WebTransferPhase::complete:WebTransferPhase::ready;
    return true;
}
}
