#include "product_diagnostics.hpp"
#include "thm/mock_diagnostics.hpp"
#include <cstdio>
#include <cstdlib>

namespace thm::qualification {
namespace {
using S=DiagnosticPresentationState;
[[noreturn]] void fail(char const* message){
    std::fprintf(stderr,"THERMION_PRODUCT_DIAGNOSTICS_FAIL %s\n",message);std::exit(1);
}
void require(bool pass,char const* label){if(!pass)fail(label);}
void emit(char const* name,DiagnosticHistoryView const& h,DiagnosticRamView const& r,
    DiagnosticFlashView const& f,FixtureReset reset){
    // Closed, fixed-schema passive output: no arbitrary text, secrets or network.
    std::printf("THERMION_PRODUCT_DIAGNOSTICS_STATE {\"schema\":1,\"scope\":\"software_fixture\",\"case\":\"%s\",\"history\":\"%s\",\"reset\":\"%s\",\"events\":[",
        name,diagnostic_state(h.state),fixture_reset(reset));
    auto const& d=h.snapshot;
    for(std::size_t i=0;i<d.count;++i){
        auto const& e=d.entries[i];auto const& v=e.event;
        std::printf("%s{\"seq\":%llu,\"signal\":\"%s\",\"reason_mask\":%u,\"age_ticks\":%llu}",
            i?",":"",static_cast<unsigned long long>(v.sequence),diagnostic_signal(v.signal),
            static_cast<unsigned>(v.reasons),static_cast<unsigned long long>(*e.age));
    }
    std::printf("],\"evicted\":%llu,\"rejected\":%llu,\"ram\":\"%s\",\"ram_values\":",
        static_cast<unsigned long long>(d.evicted),static_cast<unsigned long long>(d.rejected),diagnostic_state(r.state));
    if(r.state==S::current)std::printf("{\"free_bytes\":%zu,\"allocated_bytes\":%zu,\"largest_free_block\":%zu,\"minimum_free_bytes\":%zu,\"age_us\":%llu}",
        r.free_bytes,r.allocated_bytes,r.largest_free_block,r.minimum_free_bytes,static_cast<unsigned long long>(r.age_us));
    else std::printf("null");
    std::printf(",\"flash\":\"%s\",\"flash_values\":",diagnostic_state(f.state));
    if(f.state==S::current)std::printf("{\"image_bytes\":%llu,\"slot_bytes\":%llu,\"remaining_bytes\":%llu}",
        static_cast<unsigned long long>(f.image_bytes),static_cast<unsigned long long>(f.slot_bytes),static_cast<unsigned long long>(f.remaining_bytes));
    else std::printf("null");
    std::printf(",\"cpu\":\"unavailable\",\"rf\":\"unavailable\",\"device_measured\":false}\n");
}
}
[[noreturn]] void product_diagnostics_fixture(){
    using D=DiagnosticSignal;using R=DiagnosticStatus;
    Tick clock=10;const ClockPort port{&clock,[](void const* p) noexcept{return *static_cast<Tick const*>(p);}};
    MockDiagnostics owner(port,1);
    const ResourceSample sample{ResourceSampleStatus::sampled,100,110,1024,512,512,768};
    const auto ram=present_diagnostic_ram(sample,120);
    const auto flash=present_diagnostic_flash(1024,2048);
    require(ram.state==S::current&&ram.age_us==10&&flash.state==S::current&&flash.remaining_bytes==1024,"fixture resource values");
    emit("unavailable",present_diagnostic_history({},1,{}),{},{},FixtureReset::unavailable);
    require(owner.record(D::startup)==R::recorded,"startup event");
    ++clock;require(owner.record(D::fault_observed,1)==R::recorded,"fault event");
    auto snap=owner.snapshot();auto view=present_diagnostic_history(snap,1,clock+2);
    require(view.state==S::current&&view.snapshot.count==2&&view.snapshot.entries[0].age==3,"receipt ages");
    emit("current",view,ram,flash,FixtureReset::power_on);
    for(unsigned i=0;i<10;++i){++clock;require(owner.record(D::gate_denied)==R::recorded,"ring record");}
    snap=owner.snapshot();view=present_diagnostic_history(snap,1,clock);
    require(view.state==S::current&&view.snapshot.count==diagnostic_capacity&&view.snapshot.evicted==4&&
        view.snapshot.entries[0].event.sequence==5,"bounded evicted history");
    emit("overflow",view,ram,flash,FixtureReset::power_on);
    require(owner.record(D::startup,1)==R::invalid_event,"invalid event rejected");
    snap=owner.snapshot();view=present_diagnostic_history(snap,1,clock);
    require(view.state==S::current&&view.snapshot.rejected==1&&view.snapshot.count==8,"rejection not event");
    emit("rejected",view,ram,flash,FixtureReset::power_on);
    auto stale=present_diagnostic_history(snap,1,clock+diagnostic_fixture_max_age+1);
    require(stale.state==S::stale&&stale.snapshot.count==0,"stale clear");
    emit("stale",stale,{},{},FixtureReset::unavailable);
    auto wrong=snap;wrong.entries[0].event.session=2;
    auto invalid=present_diagnostic_history(wrong,1,clock);
    require(invalid.state==S::invalid&&invalid.snapshot.count==0,"foreign event");
    require(present_diagnostic_history(snap,2,clock).state==S::invalid,"foreign session");
    wrong=snap;wrong.count=9;require(present_diagnostic_history(wrong,1,clock).state==S::invalid,"invalid count");
    wrong=snap;wrong.entries[0].age=0;require(present_diagnostic_history(wrong,1,clock).state==S::invalid,"contradictory age");
    wrong=snap;wrong.counters_saturated=true;require(present_diagnostic_history(wrong,1,clock).state==S::invalid,"saturated counter");
    emit("invalid",invalid,{},{},FixtureReset::unavailable);
    auto bad_ram=sample;bad_ram.largest_free_block=2048;
    auto invalid_ram=present_diagnostic_ram(bad_ram,120);
    auto invalid_flash=present_diagnostic_flash(2049,2048);
    require(invalid_ram.state==S::invalid&&!invalid_ram.free_bytes&&invalid_flash.state==S::invalid&&!invalid_flash.slot_bytes,"invalid resource clear");
    emit("resource_invalid",view,invalid_ram,invalid_flash,FixtureReset::power_on);
    const auto stale_ram=present_diagnostic_ram(sample,10111);
    require(stale_ram.state==S::stale&&!stale_ram.free_bytes,"RAM age clear");
    require(present_diagnostic_ram(sample,109).state==S::invalid,"RAM future");
    require(present_diagnostic_ram({},120).state==S::unavailable&&present_diagnostic_flash({},2048).state==S::invalid,"missing resource");
    emit("resource_stale",view,stale_ram,{},FixtureReset::power_on);
    --clock;snap=owner.snapshot();auto lost=present_diagnostic_history(snap,1,clock);
    require(lost.state==S::unavailable&&lost.snapshot.count==0,"clock regressed terminal");
    emit("clock_loss",lost,{},{},FixtureReset::unavailable);
    MockDiagnostics restarted(port,2);require(restarted.record(D::startup)==R::recorded,"fresh owner");
    auto fresh=present_diagnostic_history(restarted.snapshot(),2,clock);
    require(fresh.state==S::current&&fresh.snapshot.count==1&&!fresh.snapshot.evicted&&fresh.snapshot.latest_sequence==1,"reset history not inherited");
    emit("restart",fresh,{},{},FixtureReset::software_reset);
    std::puts("THERMION_PRODUCT_DIAGNOSTICS_JOURNEY 10/10 PASS");
    std::fflush(stdout);std::exit(0);
}
}
