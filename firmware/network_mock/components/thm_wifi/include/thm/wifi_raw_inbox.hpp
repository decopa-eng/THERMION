#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace thm {
// Unattributed provider observations, not LinkEvents or ready tokens.
// Raw IPv4 fields retain SDK representation; no byte-order conversion.
enum class RawWifiKind : std::uint8_t { association, ipv4, loss, sta_start };
struct RawWifiNotice {
    RawWifiKind kind{};
    std::uint32_t address{},netmask{},gateway{};
    bool changed{};
    constexpr bool operator==(RawWifiNotice const&) const noexcept=default;
};
enum class RawWifiRead : std::uint8_t { empty, notice, lost };
struct RawWifiSample {
    RawWifiRead status{RawWifiRead::empty};
    RawWifiNotice notice{};
};
// Serialized storage only. Platform owns all synchronization and lifetime.
// A loss is sticky for the lifetime of this instance; no reset/rearm API.
// Owner must construct a different instance only after real quiescence.
class WifiRawInbox final {
    static constexpr std::size_t capacity_=4;
    std::array<RawWifiNotice,capacity_> entries_{};
    std::size_t head_{},count_{};
    bool lost_{};
public:
    WifiRawInbox() noexcept=default;
    WifiRawInbox(WifiRawInbox const&)=delete;
    WifiRawInbox& operator=(WifiRawInbox const&)=delete;
    void retire() noexcept {
        lost_=true;head_=0;count_=0;entries_={};
    }
    [[nodiscard]] bool post(RawWifiNotice n) noexcept {
        if(lost_)return false;
        if((n.kind!=RawWifiKind::association&&n.kind!=RawWifiKind::ipv4&&n.kind!=RawWifiKind::sta_start)||
           ((n.kind==RawWifiKind::association||n.kind==RawWifiKind::sta_start)&&(n.address||n.netmask||n.gateway||n.changed))||
           (n.kind==RawWifiKind::ipv4&&!n.address)||count_==capacity_){
            retire();return false;
        }
        entries_[(head_+count_)%capacity_]=n;++count_;return true;
    }
    // Startup-specific destructive snapshot. No positive raw payload is
    // copied; any pending non-start event or multiple events is sticky loss.
    [[nodiscard]] RawWifiRead take_start_only() noexcept {
        if(lost_)return RawWifiRead::lost;
        if(!count_)return RawWifiRead::empty;
        if(count_!=1||entries_[head_].kind!=RawWifiKind::sta_start){
            retire();return RawWifiRead::lost;
        }
        entries_[head_]={};head_=(head_+1)%capacity_;--count_;
        return RawWifiRead::notice;
    }
    [[nodiscard]] RawWifiSample take() noexcept {
        if(lost_)return {RawWifiRead::lost,{}};
        if(!count_)return {};
        auto const n=entries_[head_];
        entries_[head_]={};head_=(head_+1)%capacity_;--count_;
        return {RawWifiRead::notice,n};
    }
};
}
