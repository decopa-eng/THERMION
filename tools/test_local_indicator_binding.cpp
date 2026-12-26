#include "thm/mock_local_indicator.hpp"
#include "thm/mock_diagnostics.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){
    ++checks;
    if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}
}
using H=MockHistoryIndicator;
using D=MockIndicatorDelivery;
struct Sink {
    unsigned calls{};
    H last{H::unknown};
    bool accept{true};
    static bool present(void* p,H value) noexcept {
        auto& s=*static_cast<Sink*>(p);++s.calls;
        if(!s.accept)return false;
        s.last=value;return true;
    }
};
}
static_assert(!std::is_copy_constructible_v<MockLocalIndicator>);
static_assert(!std::is_move_constructible_v<MockLocalIndicator>);
int main(){
    ManualClock clock;
    MockDiagnostics diag(clock.port(),12);
    Sink sink;
    MockLocalIndicator ui({&sink,Sink::present});
    auto const empty=diag.snapshot();
    check(ui.present(empty)==D::delivered_mock&&sink.last==H::timed_history&&sink.calls==1,"empty valid timed history");
    check(diag.record(DiagnosticSignal::fault_observed,fault_bit(MockFault::sensor_open))==DiagnosticStatus::recorded,"actual diagnostic event");
    check(clock.advance(1),"fixture advance");
    auto const history=diag.snapshot();
    check(ui.present(history)==D::delivered_mock&&sink.last==H::timed_history&&sink.calls==2,"fault event remains history only");
    auto untimed=history;untimed.evaluated_at.reset();
    for(std::size_t i=0;i<untimed.count;++i)untimed.entries[i].age.reset();
    check(ui.present(untimed)==D::delivered_mock&&sink.last==H::historical&&sink.calls==3,"unknown evaluation time");
    auto corrupt=history;corrupt.entries[0].event.sequence=0;
    check(ui.present(corrupt)==D::delivered_mock&&sink.last==H::unknown&&sink.calls==4,"corrupt history explicitly clears indicator");
    check(ui.present(diag.snapshot(DiagnosticCursor{12,0}))==D::delivered_mock&&sink.last==H::unknown&&sink.calls==5,"incremental page not full history");
    check(ui.present(history)==D::delivered_mock&&sink.last==H::timed_history&&sink.calls==6,"restore valid history");
    sink.accept=false;
    check(ui.present(corrupt)==D::unavailable&&sink.last==H::timed_history&&sink.calls==7,"failed clear is not successful delivery");
    check(ui.present(history)==D::unavailable&&sink.calls==8,"no implicit retry");
    MockLocalIndicator absent({});
    MockLocalIndicator missing_context({nullptr,Sink::present});
    MockLocalIndicator missing_callback({&sink,nullptr});
    check(absent.present(history)==D::unavailable,"absent sink");
    check(missing_context.present(history)==D::unavailable,"missing sink context");
    check(missing_callback.present(history)==D::unavailable&&sink.calls==8,"missing callback cannot invoke sink");
    sink.accept=true;
    check(ui.present(corrupt)==D::delivered_mock&&sink.last==H::unknown&&sink.calls==9,"explicit later clear");
    std::printf("THERMION_LOCAL_INDICATOR_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
