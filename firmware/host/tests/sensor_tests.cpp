#include "thm/mock_sensor.hpp"
#include <cstdio>
#include <limits>
using namespace thm;
namespace {
unsigned checks{}, failures{};
void check(bool value, char const* label) {
    ++checks;
    if(!value) { ++failures; std::fprintf(stderr,"FAIL %s\n",label); }
}
// All numbers are arbitrary synthetic test coordinates, never physical settings.
constexpr MockSensorConfig config{11,22,{1,2,3},10,2};
constexpr MockObservation obs(SensorRole role, std::uint64_t seq=1, std::uint64_t cohort=1, Tick t=10) {
    return {role,role==SensorRole::chamber?11U:22U,config.epoch,seq,cohort,t,Acquisition::valid,17,2};
}
constexpr auto a=SensorRole::chamber, b=SensorRole::element;
constexpr auto valid=SampleStatus::valid;
constexpr auto coherent=SnapshotStatus::coherent_mock;
bool pair(MockSensor& s, Tick time=10) {
    return s.submit(obs(a),time)==valid && s.submit(obs(b),time)==valid;
}
}
int main() {
    MockSensor s(config);
    check(s.snapshot(10).status==SnapshotStatus::incomplete_or_invalid,"missing pair");
    check(s.submit(obs(a),10)==valid,"first input");
    check(s.snapshot(10).channels[1].status==SampleStatus::missing,"missing second");
    check(s.submit(obs(b),10)==valid && s.snapshot(10).status==coherent,"pair");
    check(s.snapshot(20).status==coherent,"inclusive age boundary");
    check(s.snapshot(21).channels[0].status==SampleStatus::stale,"age expiration");
    check(s.submit(obs(b,2,2,21),21)==valid,"second renewal");
    check(s.snapshot(21).channels[0].status==SampleStatus::stale,"other channel cannot refresh");
    check(s.submit(obs(a,2,2,21),21)==valid && s.snapshot(21).status==coherent,"fresh pair");
    check(s.submit(obs(a,2,2,21),21)==SampleStatus::replay_or_order,"duplicate");
    check(s.snapshot(21).channels[0].status==SampleStatus::replay_or_order,"duplicate invalidates");
    check(s.submit(obs(a,3,3,22),22)==valid,"newer recovers mock observation");
    check(s.snapshot(22).status==SnapshotStatus::incoherent,"different cohort");
    check(s.submit(obs(b,3,3,24),24)==valid && s.snapshot(24).status==coherent,"inclusive skew");
    check(s.submit(obs(a,4,4,25),25)==valid,"new cohort a");
    check(s.submit(obs(b,4,4,28),28)==valid && s.snapshot(28).status==SnapshotStatus::incoherent,"excess skew");
    // Every invalid epoch member, wrong role/channel, ordering and future value.
    for(unsigned k=0;k<3;++k) {
        MockSensor t(config);
        check(pair(t),"epoch setup");
        auto x=obs(a,2,2,11);
        if(k==0) ++x.epoch.mapping;
        if(k==1) ++x.epoch.calibration;
        if(k==2) ++x.epoch.timebase;
        check(t.submit(x,11)==SampleStatus::epoch_mismatch,"epoch mismatch");
        check(t.snapshot(11).status!=coherent,"epoch excludes pair");
    }
    MockSensor identity(config);
    check(pair(identity),"identity setup");
    auto swapped=obs(a,2,2,11); swapped.channel_id=22;
    check(identity.submit(swapped,11)==SampleStatus::identity_mismatch,"swapped channel");
    check(identity.snapshot(11).channels[0].raw->sequence==1,"no old observation renewal");
    auto malformed=obs(a,2,2,12); malformed.role=static_cast<SensorRole>(99);
    check(identity.submit(malformed,12)==SampleStatus::malformed,"unknown role");
    check(identity.snapshot(12).channels[1].status==SampleStatus::malformed,"unknown role invalidates both");
    MockSensor order(config);
    check(pair(order),"order setup");
    check(order.submit(obs(a,2,2,12),11)==SampleStatus::future_observation,"future");
    check(order.submit(obs(a,2,2,11),11)==valid,"future not committed");
    check(order.submit(obs(a,1,3,12),12)==SampleStatus::replay_or_order,"sequence regression");
    check(order.submit(obs(a,3,1,12),12)==SampleStatus::replay_or_order,"cohort regression");
    check(order.submit(obs(a,3,3,10),12)==SampleStatus::replay_or_order,"timestamp regression");
    check(order.submit(obs(a,3,3,11),12)==SampleStatus::replay_or_order,"timestamp duplicate");
    check(order.submit(obs(a,0,3,12),12)==SampleStatus::malformed,"zero sequence");
    check(order.submit(obs(a,3,0,12),12)==SampleStatus::malformed,"zero cohort");
    check(order.submit(obs(a,3,3,12),23)==SampleStatus::stale,"delayed arrival remains old");
    check(order.snapshot(23).channels[0].raw->observed_at==12,"receipt cannot change observed time");
    constexpr Acquisition faults[]{Acquisition::open_circuit,Acquisition::short_circuit,
        Acquisition::acquisition_failure,Acquisition::out_of_range,Acquisition::conversion_failure,
        static_cast<Acquisition>(99)};
    constexpr SampleStatus statuses[]{SampleStatus::open_circuit,SampleStatus::short_circuit,
        SampleStatus::acquisition_failure,SampleStatus::out_of_range,SampleStatus::conversion_failure,
        SampleStatus::malformed};
    for(unsigned i=0;i<6;++i) {
        for(auto role:{a,b}) {
            MockSensor f(config);
            check(pair(f),"fault setup");
            auto x=obs(role,2,2,11); x.acquisition=faults[i];
            check(f.submit(x,11)==statuses[i],"fault classification");
            auto view=f.snapshot(11);
            check(view.status!=coherent,"fault not coherent");
            auto const& channel=view.channels[role==a?0U:1U];
            check(channel.raw && channel.raw->acquisition==faults[i] && channel.status==statuses[i],"raw provenance retained");
            auto y=obs(role,2,2,11);
            check(f.submit(y,11)==SampleStatus::replay_or_order,"fault record not overwritten by same identity");
        }
    }
    MockSensor rollback(config);
    check(pair(rollback),"clock setup");
    check(rollback.snapshot(9).status==SnapshotStatus::clock_invalid,"time regression");
    check(rollback.submit(obs(a,2,2,20),20)==SampleStatus::clock_invalid,"clock fault latched");
    check(rollback.snapshot(20).status==SnapshotStatus::clock_invalid,"no automatic recovery");
    MockSensor absent(config);
    check(absent.submit(obs(a),std::nullopt)==SampleStatus::clock_invalid,"missing time");
    check(absent.snapshot(10).status==SnapshotStatus::clock_invalid,"missing time latched");
    for(unsigned i=0;i<5;++i) {
        auto c=config;
        if(i==0) c.chamber_id=0;
        if(i==1) c.element_id=c.chamber_id;
        if(i==2) c.epoch.mapping=0;
        if(i==3) c.epoch.calibration=0;
        if(i==4) c.epoch.timebase=0;
        MockSensor invalid(c);
        check(invalid.submit(obs(a),10)==SampleStatus::configuration_invalid,"bad config");
        check(invalid.snapshot(10).status==SnapshotStatus::configuration_invalid,"bad config snapshot");
    }
    MockSensor boundary(config);
    auto const max=std::numeric_limits<Tick>::max();
    check(boundary.submit(obs(a,1,1,max-2),max)==valid,"max tick a");
    check(boundary.submit(obs(b,1,1,max),max)==valid,"max tick b");
    check(boundary.snapshot(max).status==coherent,"max tick no overflow");
    check(boundary.snapshot(0).status==SnapshotStatus::clock_invalid,"wrap fails closed");
    MockSensor isolated(config);
    check(isolated.snapshot(10).status==SnapshotStatus::incomplete_or_invalid,"instance isolation");
    std::printf("THERMION_SENSOR_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
