// Supplemental local regression: one safety owner across changing evidence.
#include "thm/mock_deadline_health.hpp"
#include "thm/mock_deadline_input.hpp"
#include "thm/manual_clock.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{}, failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr auto bit=fault_bit(MockFault::deadline);
struct CountedPort {
    MockDeadlinePort upstream;
    unsigned reads{};
    static MockDeadlineObservation read(void* p) noexcept {
        auto& self=*static_cast<CountedPort*>(p);
        ++self.reads;
        return self.upstream.current();
    }
    MockDeadlinePort port() & noexcept{return {this,read};}
};
}
int main(){
    ManualClock clock;
    MockDeadlineHealth witness(clock.port(),5);
    CountedPort observed{witness.port()};
    MockSafety safety({{11,22,{1,2,3},10,2},7,100,200});
    MockSafetyInput input{};
    input.config_generation=7;input.authority_generation=1;
    input.deadline=MockEvidence::satisfied;
    input.now=clock.port().now();
    auto first=evaluate_with_mock_deadline(safety,input,observed.port());
    check((first.current&bit)!=0&&(first.latched&bit)!=0&&first.inhibited(),"missing latches deadline fault");
    check(observed.reads==1,"exactly one provider read");
    check(clock.advance(1),"advance");
    check(witness.complete().status==MockDeadlineStatus::timely,"explicit completion");
    input.now=clock.port().now();
    auto recovered=evaluate_with_mock_deadline(safety,input,observed.port());
    check((recovered.current&bit)==0&&(recovered.latched&bit)!=0&&recovered.inhibited(),"timely input does not clear latched fault");
    check(observed.reads==2,"one new provider read");
    check(clock.advance(4),"reach exclusive boundary");
    input.now=clock.port().now();
    auto expired=evaluate_with_mock_deadline(safety,input,observed.port());
    check((expired.current&bit)!=0&&(expired.latched&bit)!=0&&expired.inhibited(),"expiry relatches active fault");
    check(expired.incident>recovered.incident,"recurrence advances incident");
    check(observed.reads==3,"expiry evaluated once");
    auto absent=evaluate_with_mock_deadline(safety,input,{});
    check((absent.current&bit)!=0&&absent.inhibited()&&observed.reads==3,"absent provider cannot inherit timely state");
    std::printf("THERMION_DEADLINE_STATEFUL %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
