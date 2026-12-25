#include "thm/mock_safety.hpp"
#include "thm/mock_sensor.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label) {
    ++checks;
    if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}
}
constexpr MockSensorConfig sensor{11,22,{1,2,3},10,2};
constexpr MockSafetyConfig config{sensor,7,100,200};
constexpr auto good=MockEvidence::satisfied;
constexpr auto has(MockFaultMask m,MockFault f){return (m&fault_bit(f))!=0;}
MockSafetyInput healthy(Tick t=10) {
    MockSensor service(sensor);
    auto a=MockObservation{SensorRole::chamber,11,sensor.epoch,1,1,t,Acquisition::valid,17,2};
    auto b=MockObservation{SensorRole::element,22,sensor.epoch,1,1,t,Acquisition::valid,18,3};
    check(service.submit(a,t)==SampleStatus::valid && service.submit(b,t)==SampleStatus::valid,"fixture pair");
    return {t,service.snapshot(t),7,1,true,good,good,good,good,good,good};
}
template<class F> void reject(MockFault fault,F mutate) {
    MockSafety supervisor(config);
    auto in=healthy();
    mutate(in);
    auto const d=supervisor.evaluate(in);
    check(has(d.current,fault)&&has(d.latched,fault)&&d.inhibited(),"fault inhibits and latches");
    check(supervisor.acknowledge(in,d.incident)==MockAcknowledge::refused,"fault acknowledgement refused");
}
}
static_assert(!std::is_copy_constructible_v<MockSafety>);
static_assert(!std::is_convertible_v<MockControlSnapshot,MockSnapshot>);
int main(){
    MockSafety supervisor(config);
    auto in=healthy();
    auto d=supervisor.evaluate(in);
    check(d.current==0&&d.latched==0&&d.inhibited(),"healthy mock still inhibited");
    in.stop_asserted=false;
    check(supervisor.evaluate(in).inhibited(),"no release even without STOP");
    reject(MockFault::config,[](auto& x){x.config_generation=8;});
    reject(MockFault::clock,[](auto& x){x.now.reset();});
    reject(MockFault::snapshot,[](auto& x){x.raw.context.evaluated_at=9;});
    reject(MockFault::snapshot,[](auto& x){x.raw.context.evaluated_at=11;});
    reject(MockFault::snapshot,[](auto& x){x.raw.context.evaluated_at.reset();});
    reject(MockFault::snapshot,[](auto& x){x.raw.context.epoch.reset();});
    reject(MockFault::snapshot,[](auto& x){++x.raw.context.epoch->timebase;});
    reject(MockFault::snapshot,[](auto& x){x.raw.status=SnapshotStatus::incoherent;});
    reject(MockFault::snapshot,[](auto& x){x.raw.status=static_cast<SnapshotStatus>(99);});
    reject(MockFault::snapshot,[](auto& x){x.raw.channels[0].raw.reset();});
    reject(MockFault::snapshot,[](auto& x){x.raw.channels[1].status=SampleStatus::open_circuit;});
    reject(MockFault::snapshot,[](auto& x){x.raw.channels[0].raw->acquisition=Acquisition::short_circuit;});
    reject(MockFault::identity,[](auto& x){x.raw.channels[0].raw->channel_id=22;});
    reject(MockFault::identity,[](auto& x){x.raw.channels[1].raw->role=SensorRole::chamber;});
    reject(MockFault::identity,[](auto& x){++x.raw.channels[0].raw->epoch.mapping;});
    reject(MockFault::identity,[](auto& x){x.raw.channels[0].raw->sequence=0;});
    reject(MockFault::identity,[](auto& x){x.raw.channels[1].raw->cohort=0;});
    reject(MockFault::age,[](auto& x){x.raw.channels[0].raw->observed_at=11;});
    reject(MockFault::age,[](auto& x){x.now=21;x.raw.context.evaluated_at=21;});
    reject(MockFault::coherence,[](auto& x){++x.raw.channels[1].raw->cohort;});
    reject(MockFault::coherence,[](auto& x){x.raw.channels[1].raw->observed_at=7;});
    reject(MockFault::chamber_bound,[](auto& x){x.raw.channels[0].raw->synthetic_value=98;});
    reject(MockFault::element_bound,[](auto& x){x.raw.channels[1].raw->synthetic_value=197;});
    reject(MockFault::element_bound,[](auto& x){x.raw.channels[1].raw->synthetic_value=std::numeric_limits<std::int32_t>::max();x.raw.channels[1].raw->synthetic_uncertainty=std::numeric_limits<std::uint32_t>::max();});
    using Field=MockEvidence MockSafetyInput::*;
    constexpr Field fields[]{&MockSafetyInput::deadline,&MockSafetyInput::cooling,&MockSafetyInput::protection,&MockSafetyInput::consistency,&MockSafetyInput::fault_restore,&MockSafetyInput::maintenance_clear};
    constexpr MockFault faults[]{MockFault::deadline,MockFault::cooling,MockFault::protection,MockFault::contradiction,MockFault::restore,MockFault::maintenance};
    for(std::size_t i=0;i<6;++i)
        for(auto state:{MockEvidence::unknown,MockEvidence::failed,static_cast<MockEvidence>(99)})
            reject(faults[i],[=](auto& x){x.*fields[i]=state;});
    reject(MockFault::authority,[](auto& x){x.authority_generation=0;});
    MockSafety latch(config);
    auto bad=healthy();
    bad.cooling=MockEvidence::failed;bad.protection=MockEvidence::unknown;
    auto both=latch.evaluate(bad);
    check(has(both.latched,MockFault::cooling)&&has(both.latched,MockFault::protection),"multiple faults");
    auto recovered=healthy(11);
    recovered.stop_asserted=false;
    auto still=latch.evaluate(recovered);
    check(still.current==0&&still.latched==both.latched&&still.inhibited(),"healthy data cannot clear latch");
    check(latch.acknowledge(recovered,both.incident)==MockAcknowledge::refused,"STOP required");
    recovered.stop_asserted=true;
    check(latch.acknowledge(recovered,both.incident)==MockAcknowledge::cleared_without_rearm,"explicit acknowledgement");
    check(latch.evaluate(recovered).latched==0&&latch.evaluate(recovered).inhibited(),"cleared still inhibited");
    MockSafety time(config);
    check(time.evaluate(healthy(20)).current==0,"clock baseline");
    check(has(time.evaluate(healthy(19)).current,MockFault::clock),"clock regression");
    check(time.acknowledge(healthy(21),1)==MockAcknowledge::refused,"terminal clock fault");
    MockSafety authority(config);
    auto high=healthy();high.authority_generation=2;
    check(authority.evaluate(high).current==0,"authority baseline");
    check(has(authority.evaluate(healthy()).current,MockFault::authority),"authority regression");
    MockSafety isolated(config);
    check(isolated.evaluate(healthy()).latched==0,"instance isolation");
    auto wrong=config;wrong.sensor.element_id=wrong.sensor.chamber_id;
    MockSafety invalid(wrong);
    check(has(invalid.evaluate(healthy()).current,MockFault::config),"invalid configuration");
    check(invalid.acknowledge(healthy(),1)==MockAcknowledge::refused,"invalid config cannot clear");
    MockSafety max_time(config);
    auto m=healthy(std::numeric_limits<Tick>::max());
    check(max_time.evaluate(m).current==0,"maximum tick");
    check(has(max_time.evaluate(healthy(0)).current,MockFault::clock),"wrap rejected");
    // Acknowledgement is bound to the current fault incident, never to
    // a previously observed reason mask or a cached successful evaluation.
    MockSafety incidents(config);
    auto i=healthy();
    check(incidents.acknowledge(i,0)==MockAcknowledge::refused,"no incident to acknowledge");
    i.cooling=MockEvidence::failed;
    auto first=incidents.evaluate(i);
    check(first.incident==1,"first incident");
    check(incidents.evaluate(i).incident==first.incident,"continuous fault does not churn incident");
    auto clean=healthy(11);
    check(incidents.evaluate(clean).latched==first.latched,"latent incident survives recovery");
    i=healthy(12); i.cooling=MockEvidence::failed;
    auto recurring=incidents.evaluate(i);
    check(recurring.incident==first.incident+1 && recurring.latched==first.latched,"same fault recurrence new incident");
    clean=healthy(13);
    check(incidents.acknowledge(clean,first.incident)==MockAcknowledge::refused,"old acknowledgement refused");
    check(incidents.evaluate(clean).latched!=0,"old acknowledgement preserves latch");
    check(incidents.acknowledge(clean,recurring.incident)==MockAcknowledge::cleared_without_rearm,"current incident cleared only");
    check(incidents.acknowledge(clean,recurring.incident)==MockAcknowledge::refused,"duplicate clear refused");
    i=healthy(14); i.deadline=MockEvidence::failed;
    auto next=incidents.evaluate(i);
    check(next.incident>recurring.incident&&next.inhibited(),"new incident after clear");
    i.protection=MockEvidence::failed;
    auto expanded=incidents.evaluate(i);
    check(expanded.incident>next.incident,"new active reason rotates incident");
    check(incidents.acknowledge(i,next.incident)==MockAcknowledge::refused,"old incident plus active fault refused");
    clean=healthy(15);
    check(incidents.acknowledge(clean,next.incident)==MockAcknowledge::refused,"old incident after recovery refused");
    check(incidents.acknowledge(clean,expanded.incident)==MockAcknowledge::cleared_without_rearm,"new incident acknowledged");
    // Distinct observed acquisition fault reasons survive invalid raw status.
    constexpr Acquisition acquisition_faults[]{Acquisition::open_circuit,Acquisition::short_circuit,
        Acquisition::acquisition_failure,Acquisition::out_of_range,Acquisition::conversion_failure};
    constexpr SampleStatus sample_faults[]{SampleStatus::open_circuit,SampleStatus::short_circuit,
        SampleStatus::acquisition_failure,SampleStatus::out_of_range,SampleStatus::conversion_failure};
    constexpr MockFault reason_faults[]{MockFault::sensor_open,MockFault::sensor_short,
        MockFault::sensor_acquisition,MockFault::sensor_range,MockFault::sensor_conversion};
    for(std::size_t k=0;k<5;++k) {
        for(std::size_t ch=0;ch<2;++ch) {
            reject(reason_faults[k],[=](auto& x){x.raw.channels[ch].status=sample_faults[k];});
            reject(reason_faults[k],[=](auto& x){x.raw.channels[ch].raw->acquisition=acquisition_faults[k];});
        }
    }
    std::printf("THERMION_SAFETY_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
