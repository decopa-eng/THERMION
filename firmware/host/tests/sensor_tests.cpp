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
    // Raw and control are different contracts. The synthetic two-point mean
    // is not a physical algorithm or temperature conversion.
    MockSensor filtered(config);
    check(pair(filtered),"filter setup");
    auto first=filtered.control_snapshot(10);
    check(first.status==coherent && first.channels[0] &&
        first.channels[0]->synthetic_mean==17 && !first.channels[0]->predecessor_sequence,"first sample unfiltered");
    auto p=obs(a,2,2,11); p.synthetic_value=31;
    auto q=obs(b,2,2,11); q.synthetic_value=-8;
    check(filtered.submit(p,11)==valid,"filter second a");
    check(!filtered.control_snapshot(11).channels[0],"partial pair no control");
    check(filtered.submit(q,11)==valid,"filter second b");
    auto f=filtered.control_snapshot(11);
    auto raw=filtered.snapshot(11);
    check(f.channels[0] && f.channels[0]->synthetic_mean==24 &&
        f.channels[0]->sequence==2 && f.channels[0]->predecessor_sequence==1 &&
        f.channels[0]->predecessor_time==10 && f.channels[0]->observed_at==11,"mean provenance a");
    check(f.channels[1] && f.channels[1]->synthetic_mean==4,"mean truncates toward zero");
    check(raw.channels[0].raw && raw.channels[0].raw->synthetic_value==31 &&
        raw.channels[1].raw && raw.channels[1].raw->synthetic_value==-8,"raw unchanged by filter");
    auto expired=filtered.control_snapshot(21);
    check(expired.channels[0] && expired.channels[0]->synthetic_mean==31 &&
        !expired.channels[0]->predecessor_sequence,"old predecessor expires independently");
    check(!filtered.control_snapshot(22).channels[0],"stale pair no control");
    p=obs(a,3,3,22); p.synthetic_value=50;
    q=obs(b,3,3,22); q.synthetic_value=50;
    check(filtered.submit(p,22)==valid && filtered.submit(q,22)==valid,"fresh after gap");
    check(filtered.control_snapshot(22).channels[0]->synthetic_mean==50,"no stale history");
    p=obs(a,4,4,23); p.acquisition=Acquisition::open_circuit;
    check(filtered.submit(p,23)==SampleStatus::open_circuit,"filter fault");
    check(!filtered.control_snapshot(23).channels[0] &&
        filtered.snapshot(23).channels[0].status==SampleStatus::open_circuit,"raw fault immediate");
    p=obs(a,5,5,24); p.synthetic_value=-31;
    q=obs(b,5,5,24); q.synthetic_value=-10;
    check(filtered.submit(p,24)==valid && filtered.submit(q,24)==valid,"fault recovery samples");
    check(filtered.control_snapshot(24).channels[0]->synthetic_mean==-31 &&
        !filtered.control_snapshot(24).channels[1]->predecessor_sequence,"fault/gap reset filter");
    // Rejected deliveries invalidate previous filter history too.
    check(filtered.submit(p,24)==SampleStatus::replay_or_order,"replay invalidates filter");
    check(!filtered.control_snapshot(24).channels[0],"replay no derived output");
    p=obs(a,6,6,25); p.synthetic_value=-40;
    q=obs(b,6,6,25); q.synthetic_value=20;
    check(filtered.submit(p,25)==valid && filtered.submit(q,25)==valid,"after replay");
    check(filtered.control_snapshot(25).channels[0]->synthetic_mean==-40,"history not resurrected");
    // int32 endpoints and signed rounding without intermediate overflow.
    MockSensor extremes(config);
    p=obs(a); p.synthetic_value=std::numeric_limits<std::int32_t>::min();
    q=obs(b); q.synthetic_value=std::numeric_limits<std::int32_t>::max();
    check(extremes.submit(p,10)==valid && extremes.submit(q,10)==valid,"extreme setup");
    p.sequence=p.cohort=2; p.observed_at=11;
    q.sequence=q.cohort=2; q.observed_at=11;
    check(extremes.submit(p,11)==valid && extremes.submit(q,11)==valid,"extreme second");
    auto e=extremes.control_snapshot(11);
    check(e.channels[0]->synthetic_mean==std::numeric_limits<std::int32_t>::min() &&
        e.channels[1]->synthetic_mean==std::numeric_limits<std::int32_t>::max(),"mean full signed range");
    p.sequence=p.cohort=3; p.observed_at=12; p.synthetic_value=std::numeric_limits<std::int32_t>::max();
    q.sequence=q.cohort=3; q.observed_at=12; q.synthetic_value=std::numeric_limits<std::int32_t>::min();
    check(extremes.submit(p,12)==valid && extremes.submit(q,12)==valid,"opposite extremes");
    check(extremes.control_snapshot(12).channels[0]->synthetic_mean==0 &&
        extremes.control_snapshot(12).channels[1]->synthetic_mean==0,"negative odd sum truncation");
    // Explicit instance epoch rotation, including recovery after time fault.
    MockSensor rotated(config);
    check(pair(rotated),"restart setup");
    check(rotated.snapshot(9).status==SnapshotStatus::clock_invalid,"restart fault setup");
    check(rotated.restart(config.epoch,0)==RestartStatus::invalid_epoch,"same epoch forbidden");
    auto next=config.epoch; ++next.timebase;
    auto lower=next; --lower.mapping;
    check(rotated.restart(lower,0)==RestartStatus::invalid_epoch,"mapping rollback forbidden");
    lower=next; --lower.calibration;
    check(rotated.restart(lower,0)==RestartStatus::invalid_epoch,"calibration rollback forbidden");
    check(rotated.restart(next,std::nullopt)==RestartStatus::clock_invalid,"restart missing time");
    check(rotated.snapshot(10).status==SnapshotStatus::clock_invalid,"failed restart retains fault");
    check(rotated.restart(next,5)==RestartStatus::restarted,"explicit new epoch");
    check(rotated.snapshot(5).channels[0].status==SampleStatus::missing &&
        !rotated.control_snapshot(5).channels[0],"restart clears observations and filter");
    check(rotated.submit(obs(a),10)==SampleStatus::epoch_mismatch,"retired event rejected");
    p=obs(a,1,1,4); p.epoch=next;
    check(rotated.submit(p,10)==SampleStatus::before_epoch_start,"pre-epoch observation rejected");
    p.observed_at=5; q=obs(b,1,1,5); q.epoch=next;
    check(rotated.submit(p,10)==valid && rotated.submit(q,10)==valid,"new epoch observations");
    check(rotated.control_snapshot(10).channels[0] &&
        rotated.control_snapshot(10).channels[0]->epoch==next &&
        !rotated.control_snapshot(10).channels[0]->predecessor_sequence,"new epoch control no old history");
    check(rotated.restart(next,10)==RestartStatus::invalid_epoch,"no repeated epoch rotation");
    auto maximum=next; maximum.timebase=std::numeric_limits<std::uint64_t>::max();
    check(rotated.restart(maximum,0)==RestartStatus::restarted,"maximum epoch allowed");
    check(rotated.restart({maximum.mapping,maximum.calibration,0},0)==RestartStatus::invalid_epoch,"epoch wrap rejected");
    auto invalid_config=config; invalid_config.element_id=invalid_config.chamber_id;
    MockSensor invalid_restart(invalid_config);
    check(invalid_restart.restart(next,0)==RestartStatus::configuration_invalid,"invalid configuration not restarted");
    // Snapshot context distinguishes an evaluation from an observation.
    MockSensor context_sensor(config);
    auto empty=context_sensor.snapshot(0);
    check(empty.context.epoch==config.epoch && empty.context.evaluated_at==0 &&
        empty.status==SnapshotStatus::incomplete_or_invalid,"empty evaluation identity at zero");
    check(pair(context_sensor),"snapshot context setup");
    auto captured=context_sensor.snapshot(11);
    auto derived=context_sensor.control_snapshot(12);
    check(captured.context.epoch==config.epoch && captured.context.evaluated_at==11,"raw evaluation context");
    check(derived.context.epoch==config.epoch && derived.context.evaluated_at==12 &&
        derived.channels[0] && derived.channels[0]->observed_at==10,"derived time not observation time");
    auto aged=context_sensor.control_snapshot(21);
    check(aged.context.evaluated_at==21 && aged.context.epoch==config.epoch &&
        aged.status==SnapshotStatus::incomplete_or_invalid && !aged.channels[0] && !aged.channels[1],"invalid aged snapshot identity");
    check(captured.context.evaluated_at==11 && captured.status==coherent,"copied snapshot not automatically refreshed");
    auto bad_time=context_sensor.snapshot(20);
    check(bad_time.context.epoch==config.epoch && !bad_time.context.evaluated_at &&
        bad_time.status==SnapshotStatus::clock_invalid,"regressed time no evaluation identity");
    auto bad_control=context_sensor.control_snapshot(30);
    check(!bad_control.context.evaluated_at && !bad_control.channels[0],"latched fault no derived evaluation");
    check(context_sensor.restart(next,0)==RestartStatus::restarted,"context epoch rotation");
    auto new_context=context_sensor.snapshot(0);
    check(new_context.context.epoch==next && new_context.context.evaluated_at==0 &&
        captured.context.epoch!=new_context.context.epoch,"new context differs from retired snapshot");
    auto invalid_context=invalid_restart.snapshot(0);
    check(!invalid_context.context.epoch && !invalid_context.context.evaluated_at,"invalid configuration has no context");
    auto invalid_derived=invalid_restart.control_snapshot(0);
    check(!invalid_derived.context.epoch && !invalid_derived.context.evaluated_at &&
        !invalid_derived.channels[0],"invalid control has no context");
    // Both paths must preserve context, pair status, newest provenance and
    // invalidity under independent instances and explicit expected outcomes.
    for(unsigned scenario=0;scenario<9;++scenario) {
        auto cfg=config;
        if(scenario==8)cfg.element_id=cfg.chamber_id;
        MockSensor raw_owner(cfg),control_owner(cfg);
        auto submit_both=[&](MockObservation const& x,Tick t) {
            check(raw_owner.submit(x,t)==control_owner.submit(x,t),"same submission outcome");
        };
        auto x=obs(a),y=obs(b);
        if(scenario==2)y.cohort=2;
        if(scenario==3)y.observed_at=13;
        if(scenario==4)x.acquisition=Acquisition::short_circuit;
        if(scenario!=0&&scenario!=8)submit_both(x,10);
        if(scenario!=0&&scenario!=1&&scenario!=8)submit_both(y,scenario==3?13:10);
        std::optional<Tick> t=10;
        if(scenario==3)t=13;
        if(scenario==5)t=21;
        if(scenario==6)t.reset();
        if(scenario==7)t=9;
        constexpr SnapshotStatus expected[]{
            SnapshotStatus::incomplete_or_invalid,SnapshotStatus::incomplete_or_invalid,
            SnapshotStatus::incoherent,SnapshotStatus::incoherent,
            SnapshotStatus::incomplete_or_invalid,SnapshotStatus::incomplete_or_invalid,
            SnapshotStatus::clock_invalid,SnapshotStatus::clock_invalid,
            SnapshotStatus::configuration_invalid};
        auto r=raw_owner.snapshot(t);auto d=control_owner.control_snapshot(t);
        check(r.status==expected[scenario]&&d.status==expected[scenario],"independent expected status");
        check(r.context.epoch==d.context.epoch&&r.context.evaluated_at==d.context.evaluated_at,"evaluation identity parity");
        check(!d.channels[0]&&!d.channels[1],"invalid pair cannot expose derived channel");
        if(scenario==6||scenario==7) {
            check(control_owner.snapshot(100).status==SnapshotStatus::clock_invalid,"control latches clock fault for raw");
            check(raw_owner.control_snapshot(100).status==SnapshotStatus::clock_invalid,"raw latches clock fault for control");
        }
    }
    MockSensor raw_owner(config),control_owner(config);
    for(auto role:{a,b}) {
        auto x=obs(role);x.synthetic_value=-21;
        check(raw_owner.submit(x,10)==valid&&control_owner.submit(x,10)==valid,"pair provenance first");
    }
    for(auto role:{a,b}) {
        auto x=obs(role,2,2,11);x.synthetic_value=10;
        check(raw_owner.submit(x,11)==valid&&control_owner.submit(x,11)==valid,"pair provenance second");
    }
    for(auto t:{Tick{11},Tick{20},Tick{21}}) {
        auto r=raw_owner.snapshot(t);auto d=control_owner.control_snapshot(t);
        check(r.status==coherent&&d.status==coherent&&r.context.evaluated_at==d.context.evaluated_at,"coherent parity");
        for(std::size_t i=0;i<2;++i) {
            check(r.channels[i].raw.has_value()&&d.channels[i].has_value(),"coherent channel presence");
            if(!r.channels[i].raw||!d.channels[i]) continue;
            auto const& x=*r.channels[i].raw;auto const& y=*d.channels[i];
            check(x.role==y.role&&x.channel_id==y.channel_id&&x.epoch==y.epoch&&
                  x.sequence==y.sequence&&x.cohort==y.cohort&&x.observed_at==y.observed_at,"derived newest provenance exact");
            check(y.synthetic_mean==(t==21?10:-5)&&y.predecessor_sequence==(t==21?std::optional<std::uint64_t>{}:std::optional<std::uint64_t>{1})&&
                  y.predecessor_time==(t==21?std::optional<Tick>{}:std::optional<Tick>{10}),"signed mean and predecessor age exact");
            check(x.synthetic_value==10&&x.synthetic_uncertainty==2,"raw value not altered");
        }
    }
    // Sequence/cohort saturation and explicit epoch recovery.
    MockSensor saturated(config);
    auto const counter_max=std::numeric_limits<std::uint64_t>::max();
    for(auto role:{a,b})
        check(saturated.submit(obs(role,counter_max-1,counter_max-1,10),10)==valid,"counter near maximum");
    for(auto role:{a,b})
        check(saturated.submit(obs(role,counter_max,counter_max,11),11)==valid,"counter maximum");
    auto saturated_view=saturated.control_snapshot(11);
    check(saturated_view.status==coherent,"maximum counter pair coherent");
    for(auto const& channel:saturated_view.channels)
        check(channel && channel->sequence==counter_max &&
              channel->predecessor_sequence==counter_max-1,"maximum predecessor retained");
    check(saturated.submit(obs(a,1,1,12),12)==SampleStatus::replay_or_order,"counter wrap rejected");
    auto wrapped=saturated.snapshot(12);
    check(wrapped.channels[0].status==SampleStatus::replay_or_order &&
          wrapped.channels[0].raw && wrapped.channels[0].raw->sequence==counter_max,"wrap cannot renew raw");
    auto wrapped_control=saturated.control_snapshot(12);
    check(wrapped_control.status==SnapshotStatus::incomplete_or_invalid &&
          !wrapped_control.channels[0]&&!wrapped_control.channels[1],"wrap invalidates derived pair");
    check(saturated.restart(next,0)==RestartStatus::restarted,"new epoch resets saturated sequence");
    for(auto role:{a,b}) {
        auto x=obs(role,1,1,0);x.epoch=next;
        check(saturated.submit(x,0)==valid,"new epoch starts sequence");
    }
    auto renewed=saturated.control_snapshot(0);
    check(renewed.status==coherent,"new epoch coherent");
    for(auto const& channel:renewed.channels)
        check(channel && channel->sequence==1 && !channel->predecessor_sequence,"no retired predecessor");
    // Strict synthetic limits are not physical timing defaults.
    auto strict_config=config;strict_config.maximum_age=0;strict_config.maximum_skew=0;
    MockSensor strict(strict_config);
    check(pair(strict),"strict pair submitted");
    check(strict.snapshot(10).status==coherent,"zero-age raw at exact tick");
    auto strict_control=strict.control_snapshot(10);
    check(strict_control.status==coherent && strict_control.channels[0] &&
          strict_control.channels[1],"zero-age derived at exact tick");
    auto strict_expired=strict.snapshot(11);
    check(strict_expired.status==SnapshotStatus::incomplete_or_invalid &&
          strict_expired.channels[0].status==SampleStatus::stale &&
          strict_expired.channels[1].status==SampleStatus::stale,"zero-age raw expires");
    auto strict_derived=strict.control_snapshot(11);
    check(strict_derived.status==SnapshotStatus::incomplete_or_invalid &&
          !strict_derived.channels[0]&&!strict_derived.channels[1],"zero-age control expires");
    auto skew_config=config;skew_config.maximum_skew=0;
    MockSensor strict_skew(skew_config);
    check(strict_skew.submit(obs(a),10)==valid && strict_skew.submit(obs(b,1,1,11),11)==valid,"strict skew inputs");
    check(strict_skew.snapshot(11).status==SnapshotStatus::incoherent &&
          strict_skew.control_snapshot(11).status==SnapshotStatus::incoherent,"zero-skew mismatch");
    // Cross every sign/parity boundary and both int32 endpoints against
    // the original wide arithmetic. Reverse sample order on the other
    // channel and verify that history metadata is unchanged.
    constexpr std::int32_t mean_values[]{
        std::numeric_limits<std::int32_t>::min(),
        std::numeric_limits<std::int32_t>::min()+1,
        -10001,-3,-2,-1,0,1,2,3,
        std::numeric_limits<std::int32_t>::max()-1,
        std::numeric_limits<std::int32_t>::max()};
    for(auto first:mean_values) for(auto second:mean_values) {
        MockSensor owner(config);
        auto x=obs(a),y=obs(b);
        x.synthetic_value=first; y.synthetic_value=second;
        check(owner.submit(x,10)==valid && owner.submit(y,10)==valid,"mean reference first pair");
        x=obs(a,2,2,11); y=obs(b,2,2,11);
        x.synthetic_value=second; y.synthetic_value=first;
        check(owner.submit(x,11)==valid && owner.submit(y,11)==valid,"mean reference second pair");
        auto const out=owner.control_snapshot(11);
        check(out.status==coherent && out.channels[0] && out.channels[1],"mean reference coherent pair");
        auto const expected=static_cast<std::int32_t>((static_cast<std::int64_t>(first)+second)/2);
        check(out.channels[0] && out.channels[1] &&
              out.channels[0]->synthetic_mean==expected && out.channels[1]->synthetic_mean==expected,
              "mean reference exact truncation");
        check(out.channels[0] && out.channels[1] &&
              out.channels[0]->predecessor_sequence==1 && out.channels[1]->predecessor_sequence==1 &&
              out.channels[0]->predecessor_time==10 && out.channels[1]->predecessor_time==10 &&
              out.channels[0]->sequence==2 && out.channels[1]->sequence==2,
              "mean reference provenance");
    }
    std::printf("THERMION_SENSOR_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
