#pragma once
#include "thm/sensor_contracts.hpp"
namespace thm {
// Serialized, synthetic local sensor read. A sample is not a safety permit.
// No calibrated physical value or qualified timing is asserted.
struct MockPolicySamplePort {
    void* context{};
    MockSnapshot (*read)(void*,std::optional<Tick>) noexcept{};
    [[nodiscard]] std::optional<MockSnapshot> current(std::optional<Tick> now) const noexcept {
        if(!context||!read)return {};
        return read(context,now);
    }
};
[[nodiscard]] inline bool coherent_mock_policy_sample(
    MockPolicySamplePort port,MockSensorConfig const& config,std::optional<Tick> now) noexcept {
    if(!now||!config.chamber_id||!config.element_id||config.chamber_id==config.element_id||
       !config.epoch.mapping||!config.epoch.calibration||!config.epoch.timebase)return false;
    auto const snap=port.current(now);
    if(!snap||snap->status!=SnapshotStatus::coherent_mock||
       snap->context.epoch!=config.epoch||snap->context.evaluated_at!=now)return false;
    for(std::size_t i=0;i<snap->channels.size();++i){
        auto const& ch=snap->channels[i];
        if(ch.status!=SampleStatus::valid||!ch.raw)return false;
        auto const& s=*ch.raw;
        if(s.role!=(i==0?SensorRole::chamber:SensorRole::element)||
           s.channel_id!=(i==0?config.chamber_id:config.element_id)||
           s.epoch!=config.epoch||s.acquisition!=Acquisition::valid||
           !s.sequence||!s.cohort||s.observed_at>*now||
           *now-s.observed_at>config.maximum_age)return false;
    }
    auto const& a=*snap->channels[0].raw;auto const& b=*snap->channels[1].raw;
    auto const skew=a.observed_at>=b.observed_at?a.observed_at-b.observed_at:b.observed_at-a.observed_at;
    return a.cohort==b.cohort&&skew<=config.maximum_skew;
}
}
