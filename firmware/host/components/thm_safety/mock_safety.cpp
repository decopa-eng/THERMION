#include "thm/mock_safety.hpp"
#include <limits>
namespace thm {
namespace {
constexpr MockFaultMask reason(SampleStatus s) noexcept {
    switch(s) {
    case SampleStatus::open_circuit: return fault_bit(MockFault::sensor_open);
    case SampleStatus::short_circuit: return fault_bit(MockFault::sensor_short);
    case SampleStatus::acquisition_failure: return fault_bit(MockFault::sensor_acquisition);
    case SampleStatus::out_of_range: return fault_bit(MockFault::sensor_range);
    case SampleStatus::conversion_failure: return fault_bit(MockFault::sensor_conversion);
    default: return 0;
    }
}
constexpr MockFaultMask reason(Acquisition s) noexcept {
    switch(s) {
    case Acquisition::open_circuit: return fault_bit(MockFault::sensor_open);
    case Acquisition::short_circuit: return fault_bit(MockFault::sensor_short);
    case Acquisition::acquisition_failure: return fault_bit(MockFault::sensor_acquisition);
    case Acquisition::out_of_range: return fault_bit(MockFault::sensor_range);
    case Acquisition::conversion_failure: return fault_bit(MockFault::sensor_conversion);
    default: return 0;
    }
}
}
MockSafety::MockSafety(MockSafetyConfig c) noexcept
    : config_(c), configured_(c.generation!=0 &&
        c.sensor.chamber_id!=0 && c.sensor.element_id!=0 &&
        c.sensor.chamber_id!=c.sensor.element_id &&
        c.sensor.epoch.mapping!=0 && c.sensor.epoch.calibration!=0 &&
        c.sensor.epoch.timebase!=0) {}
MockSafety::MockSafety(MockSafetyConfig c,std::uint64_t domain,FaultRestoreView restore) noexcept
    :MockSafety(c) {
    restore_lane_=true;
    auto const valid_record=restore.record && valid_fault_record(*restore.record,domain);
    restore_valid_=valid_record && !restore.unresolved &&
        (restore.retained_reasons & ~restore.record->reasons)==0;
    // Preserve conservative known reasons even when storage is currently
    // unavailable. Unknown bits cannot become accepted reason identifiers.
    latched_=restore.retained_reasons & known_fault_mask;
    if(valid_record) latched_|=restore.record->reasons;
    if(!restore_valid_) latched_|=fault_bit(MockFault::restore);
    if(latched_!=0) incident_=1;
}
MockSafetyDecision MockSafety::evaluate(MockSafetyInput const& in) noexcept {
    MockFaultMask current{};
    auto add=[&current](MockFault f) noexcept { current |= fault_bit(f); };
    if(!configured_ || in.config_generation!=config_.generation)
        add(MockFault::config);
    if(!in.now || (last_now_ && *in.now<*last_now_)) clock_fault_=true;
    if(clock_fault_) add(MockFault::clock);
    else last_now_=in.now;
    if(in.authority_generation==0 ||
        (last_authority_ && in.authority_generation<*last_authority_))
        add(MockFault::authority);
    else last_authority_=in.authority_generation;
    if(in.deadline!=MockEvidence::satisfied) add(MockFault::deadline);
    if(in.cooling!=MockEvidence::satisfied) add(MockFault::cooling);
    if(in.protection!=MockEvidence::satisfied) add(MockFault::protection);
    if(in.consistency!=MockEvidence::satisfied) add(MockFault::contradiction);
    if((restore_lane_ && !restore_valid_) || in.fault_restore!=MockEvidence::satisfied) add(MockFault::restore);
    if(in.maintenance_clear!=MockEvidence::satisfied) add(MockFault::maintenance);
    auto const& raw=in.raw;
    // Same-tick evaluation is necessary, not proof of live producer freshness.
    if(raw.status!=SnapshotStatus::coherent_mock || !raw.context.epoch ||
       *raw.context.epoch!=config_.sensor.epoch ||
       !raw.context.evaluated_at || !in.now ||
       *raw.context.evaluated_at!=*in.now)
        add(MockFault::snapshot);
    for(std::size_t i=0;i<raw.channels.size();++i) {
        auto const& ch=raw.channels[i];
        current |= reason(ch.status);
        if(ch.raw) current |= reason(ch.raw->acquisition);
        if(ch.status!=SampleStatus::valid || !ch.raw) {
            add(MockFault::snapshot);
            continue;
        }
        auto const& o=*ch.raw;
        auto const role=i==0?SensorRole::chamber:SensorRole::element;
        auto const id=i==0?config_.sensor.chamber_id:config_.sensor.element_id;
        if(o.role!=role || o.channel_id!=id || o.epoch!=config_.sensor.epoch ||
            o.sequence==0 || o.cohort==0) add(MockFault::identity);
        if(o.acquisition!=Acquisition::valid) add(MockFault::snapshot);
        if(!in.now || o.observed_at>*in.now ||
            *in.now-o.observed_at>config_.sensor.maximum_age) add(MockFault::age);
        // Synthetic coordinate only, conservative inclusive upper-bound rejection.
        // int32 + uint32 fits int64, including both extreme endpoints.
        auto const upper=static_cast<std::int64_t>(o.synthetic_value)+
                         static_cast<std::int64_t>(o.synthetic_uncertainty);
        auto const limit=i==0?config_.chamber_upper:config_.element_upper;
        if(upper>=static_cast<std::int64_t>(limit))
            add(i==0?MockFault::chamber_bound:MockFault::element_bound);
    }
    if(raw.channels[0].raw && raw.channels[1].raw) {
        auto const& a=*raw.channels[0].raw;
        auto const& b=*raw.channels[1].raw;
        auto const skew=a.observed_at>=b.observed_at?
            a.observed_at-b.observed_at:b.observed_at-a.observed_at;
        if(a.cohort!=b.cohort || skew>config_.sensor.maximum_skew)
            add(MockFault::coherence);
    }
    // Increment for each new active-fault transition, including recurrence of a
    // previously latched reason after it temporarily ceased being active.
    // Never recycle an exhausted incident identity.
    if((current & ~prior_current_)!=0U && !incident_exhausted_) {
        if(incident_==std::numeric_limits<std::uint64_t>::max())
            incident_exhausted_=true;
        else ++incident_;
    }
    if(incident_exhausted_) add(MockFault::incident_exhausted);
    prior_current_=current;
    latched_|=current;
    return {current,latched_,in.stop_asserted,incident_};
}
MockAcknowledge MockSafety::acknowledge(MockSafetyInput const& in,
                                        std::uint64_t expected_incident) noexcept {
    auto const decision=evaluate(in);
    if(restore_lane_ || !decision.stop_asserted || decision.current!=0 || decision.latched==0 ||
       expected_incident==0 || decision.incident!=expected_incident)
        return MockAcknowledge::refused;
    latched_=0;
    return MockAcknowledge::cleared_without_rearm;
}
}
