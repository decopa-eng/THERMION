#pragma once
#include "thm/deadline_health_contracts.hpp"
namespace thm {
// Serialized, one-shot explicit completion witness. No rearm, heartbeat,
// physical time unit, hardware watchdog or automatic scheduling guarantee.
// The borrowed clock owner must outlive this instance.
class MockDeadlineHealth final {
    ClockPort clock_;
    Tick deadline_;
    std::optional<Tick> last_{};
    std::optional<Tick> completed_{};
    bool invalid_{};
    [[nodiscard]] MockDeadlineObservation evaluate(bool completion) noexcept {
        if(invalid_)return {};
        auto const now=clock_.now();
        if(!now || (last_ && *now<*last_)){
            invalid_=true;return {};
        }
        last_=now;
        // First completion only. Late completion cannot repair a missed window.
        if(completion && !completed_ && *now<deadline_)completed_=now;
        auto status=MockDeadlineStatus::missing;
        if(*now>=deadline_)status=completed_?MockDeadlineStatus::expired:MockDeadlineStatus::late;
        else if(completed_)status=MockDeadlineStatus::timely;
        return {status,now,deadline_,completed_};
    }
public:
    explicit MockDeadlineHealth(ClockPort clock,Tick exclusive_deadline) noexcept
        :clock_(clock),deadline_(exclusive_deadline),invalid_(exclusive_deadline==0){}
    MockDeadlineHealth(MockDeadlineHealth const&)=delete;
    MockDeadlineHealth& operator=(MockDeadlineHealth const&)=delete;
    [[nodiscard]] MockDeadlineObservation observe() noexcept {return evaluate(false);}
    [[nodiscard]] MockDeadlineObservation complete() noexcept {return evaluate(true);}
    [[nodiscard]] MockDeadlinePort port() & noexcept {
        return {this,[](void* p) noexcept{return static_cast<MockDeadlineHealth*>(p)->observe();}};
    }
    MockDeadlinePort port() &&=delete;
};
}
