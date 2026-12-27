#include "candidate_printer.hpp"
#include "platform_clock.hpp"
#include <type_traits>
namespace thm::qualification {
using namespace candidate;
bool CandidatePrinter::select(NetworkStatusPort network,pa::AdvisoryConfig config,
    std::string_view serial,SnapmakerProfile profile) noexcept {
    if(closed_||owner_.index()!=0||!network.context||!network.read||
       !config.source.model||!config.source.firmware||!config.maximum_age||
       !config.activity_supported||!config.progress_supported||config.chamber_supported)return false;
    using P=pa::PrinterProvider;
    if(config.source.provider!=P::bambu&&!serial.empty())return false;
    if(config.source.provider!=P::snapmaker&&profile!=SnapmakerProfile::unconfirmed)return false;
    switch(config.source.provider){
    case P::bambu:
        if(serial.empty()||serial.size()>bambu_serial_limit)return false;
        for(char ch:serial)if(!((ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9')))return false;
        owner_.emplace<BambuReportOwner>(network,config,serial);return true;
    case P::klipper:
        owner_.emplace<MoonrakerOwner>(network,config);return true;
    case P::prusa:
        owner_.emplace<PrusaLinkOwner>(network,config);return true;
    case P::snapmaker:
        if(profile!=SnapmakerProfile::legacy_printing_only)return false;
        owner_.emplace<SnapmakerStatusOwner>(network,config,profile);return true;
    default:return false;
    }
}
bool CandidatePrinter::begin(NetworkIdentity id,std::uint64_t session,NetworkTick duration) noexcept {
    if(closed_)return false;
    const auto now=platform_monotonic_tick();
    if(!now){close();return false;}
    const auto expiry=platform_deadline(now,duration);
    return std::visit([&](auto& owner) noexcept {
        if constexpr(std::is_same_v<std::remove_cvref_t<decltype(owner)>,std::monostate>)return false;
        else return expiry&&owner.begin(id,session,*expiry,now);
    },owner_);
}
bool CandidatePrinter::submit(SessionToken token,std::span<std::uint8_t const> frame,NetworkTick duration) noexcept {
    if(closed_)return false;
    const auto now=platform_monotonic_tick();
    if(!now){close();return false;}
    const auto expiry=platform_deadline(now,duration);
    bool retire=false;
    const bool accepted=std::visit([&](auto& owner) noexcept {
        if constexpr(std::is_same_v<std::remove_cvref_t<decltype(owner)>,std::monostate>)return false;
        else {
            if(!expiry||frame.empty()||frame.size()>session_capacity||
               owner.start(token,frame.size(),*expiry,now)!=SessionResult::accepted)return false;
            if(owner.fragment(token,0,frame,true,now)!=SessionResult::complete||
               !owner.ingest(token,now)||owner.notify(token,true,now)!=SessionResult::notified){
                retire=true;return false;
            }
            return true;
        }
    },owner_);
    // Destroy only the selected provider after its visitor returns. Do not
    // signal a missing clock through the shared borrowed network owner:
    // that could retire unrelated users of the same network status.
    if(retire)close();
    return accepted;
}
NativeAdvisory CandidatePrinter::view() noexcept {
    if(closed_)return {};
    const auto now=platform_monotonic_tick();
    if(!now){close();return {};}
    return std::visit([&](auto& owner) noexcept -> NativeAdvisory {
        if constexpr(std::is_same_v<std::remove_cvref_t<decltype(owner)>,std::monostate>)return {};
        else return owner.view(now);
    },owner_);
}
void CandidatePrinter::close() noexcept {
    closed_=true;
    owner_.emplace<std::monostate>();
}
}
