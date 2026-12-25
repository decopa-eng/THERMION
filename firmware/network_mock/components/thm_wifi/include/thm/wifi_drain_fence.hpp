#pragma once
#include <cstdint>
namespace thm {
enum class WifiFencePhase : std::uint8_t { fresh, pending, observed, failed };
// Serialized one-shot marker correlation; not producer-stop proof or a link
// token. Caller must independently establish both prerequisites and reserve a
// positive event ID never reused in this event-loop lifetime. Time is monotonic.
class WifiDrainFence final {
    WifiFencePhase phase_{WifiFencePhase::fresh};
    std::int32_t id_{};
    std::uint64_t last_{},deadline_{};
    bool post_confirmed_{},seen_{};
public:
    WifiDrainFence() noexcept=default;
    WifiDrainFence(WifiDrainFence const&)=delete;
    WifiDrainFence& operator=(WifiDrainFence const&)=delete;
    [[nodiscard]] WifiFencePhase phase() const noexcept {return phase_;}
    [[nodiscard]] bool arm(std::int32_t id,std::uint64_t now,std::uint64_t deadline,
                           bool producers_quiescent,bool handlers_closed) noexcept {
        if(phase_!=WifiFencePhase::fresh)return false;
        if(id<=0||deadline<=now||!producers_quiescent||!handlers_closed){
            phase_=WifiFencePhase::failed;return false;
        }
        id_=id;last_=now;deadline_=deadline;phase_=WifiFencePhase::pending;return true;
    }
    void marker(std::int32_t id) noexcept {
        if(phase_!=WifiFencePhase::pending)return;
        if(id==id_)seen_=true;
    }
    void post_result(bool success) noexcept {
        if(phase_!=WifiFencePhase::pending)return;
        if(!success||post_confirmed_){phase_=WifiFencePhase::failed;return;}
        post_confirmed_=true;
    }
    void cancel() noexcept {
        if(phase_==WifiFencePhase::fresh||phase_==WifiFencePhase::pending)
            phase_=WifiFencePhase::failed;
    }
    [[nodiscard]] WifiFencePhase poll(std::uint64_t now) noexcept {
        if(phase_!=WifiFencePhase::pending)return phase_;
        // A marker may arrive before esp_event_post returns. It is not
        // accepted until a successful post and an in-budget control poll.
        if(now<last_||now>=deadline_){phase_=WifiFencePhase::failed;return phase_;}
        last_=now;
        if(post_confirmed_&&seen_)phase_=WifiFencePhase::observed;
        return phase_;
    }
};
}
