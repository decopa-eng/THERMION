#pragma once
#include "thm/mock_unavailable_indicator.hpp"
#include "thm/mock_board.hpp"
#include "thm/mock_diagnostics.hpp"
#include "thm/manual_clock.hpp"
#include "unavailable_indicator_bridge.hpp"
#include <cstdio>
namespace thm {
namespace indicator_witness_detail {
struct Recorder {
    mutable unsigned count{};
    mutable MockTargetHistory last{};
    static MockTargetIndicatorResult present(void const* p,MockTargetHistory value) noexcept {
        auto const& self=*static_cast<Recorder const*>(p);
        ++self.count;self.last=value;
        return static_cast<MockTargetIndicatorResult>(255);
    }
};
template<class T> concept HalPort=requires(T&& value){unavailable_indicator_port(static_cast<T&&>(value));};
template<class T> concept BridgePort=requires(T&& value){static_cast<T&&>(value).port();};
static_assert(HalPort<MockHal const&>);
static_assert(!HalPort<MockHal>);
static_assert(BridgePort<UnavailableIndicatorBridge&>);
static_assert(!BridgePort<UnavailableIndicatorBridge>);
}
[[nodiscard]] inline int unavailable_indicator_witness() noexcept {
    using namespace indicator_witness_detail;
    using D=MockIndicatorDelivery;using K=MockTargetHistory;
    unsigned n{},failed{};
    auto check=[&](bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}};
    MockBoard board;MockHal hal(board);auto target=unavailable_indicator_port(hal);
    check(!hal.indicator_available()&&!board.observe().resources_admitted,"actual unavailable HAL");
    check(target.send(K::historical)==MockTargetIndicatorResult::unavailable,"direct target refusal");
    UnavailableIndicatorBridge bridge(target);MockLocalIndicator indicator(bridge.port());
    ManualClock clock;MockDiagnostics diagnostics(clock.port(),44);
    check(indicator.present(diagnostics.snapshot())==D::unavailable,"empty history refused");
    check(diagnostics.record(DiagnosticSignal::startup)==DiagnosticStatus::recorded,"record startup");
    auto valid=diagnostics.snapshot();
    check(indicator.present(valid)==D::unavailable,"valid history refused");
    auto invalid=valid;invalid.count=diagnostic_capacity+1;
    check(indicator.present(invalid)==D::unavailable,"invalid history refused");
    Recorder record;UnavailableIndicatorBridge spy({&record,Recorder::present});
    MockLocalIndicator observed(spy.port());
    check(observed.present(valid)==D::unavailable&&record.count==1&&record.last==K::timed_history,"actual UI typed projection no success");
    auto untimed=valid;untimed.evaluated_at.reset();
    for(std::size_t i=0;i<untimed.count;++i)untimed.entries[i].age.reset();
    check(observed.present(untimed)==D::unavailable&&record.count==2&&record.last==K::historical,"untimed history not delivery");
    check(observed.present(invalid)==D::unavailable&&record.count==3&&record.last==K::unknown,"invalid history unknown not cleared");
    auto port=spy.port();
    check(!port.present(port.context,static_cast<MockHistoryIndicator>(255))&&record.count==3,"unknown consumer enum no forwarding");
    auto invalid_target=MockTargetIndicatorPort{&record,Recorder::present};
    check(invalid_target.send(static_cast<K>(255))==MockTargetIndicatorResult::unavailable&&record.count==3,"unknown target enum no callback");
    check(MockTargetIndicatorPort{}.send(K::unknown)==MockTargetIndicatorResult::unavailable,"absent port");
    check(MockTargetIndicatorPort{nullptr,Recorder::present}.send(K::unknown)==MockTargetIndicatorResult::unavailable,"absent context");
    check(MockTargetIndicatorPort{&record,nullptr}.send(K::unknown)==MockTargetIndicatorResult::unavailable,"absent callback");
    UnavailableIndicatorBridge absent(MockTargetIndicatorPort{});MockLocalIndicator absent_ui(absent.port());
    check(absent_ui.present(valid)==D::unavailable,"absent target consumer");
    std::printf("THERMION_TARGET_INDICATOR_UNAVAILABLE %u/%u\n",n-failed,n);
    return failed?1:0;
}
}
