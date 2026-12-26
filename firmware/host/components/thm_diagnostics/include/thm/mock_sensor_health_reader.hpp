#pragma once
#include "thm/sensor_health_contracts.hpp"
namespace thm {
namespace sensor_health_detail {
template<class T>
[[nodiscard]] constexpr MockSensorHealthIdentity identity(T const& v) noexcept {
    return {v.role,v.channel_id,v.epoch,v.sequence,v.cohort,v.observed_at};
}
[[nodiscard]] constexpr bool known_quality(SampleStatus s) noexcept {
    switch(s){
    case SampleStatus::missing:case SampleStatus::valid:case SampleStatus::open_circuit:
    case SampleStatus::short_circuit:case SampleStatus::acquisition_failure:
    case SampleStatus::out_of_range:case SampleStatus::conversion_failure:
    case SampleStatus::identity_mismatch:case SampleStatus::epoch_mismatch:
    case SampleStatus::replay_or_order:case SampleStatus::future_observation:
    case SampleStatus::stale:case SampleStatus::clock_invalid:case SampleStatus::malformed:
    case SampleStatus::configuration_invalid:case SampleStatus::before_epoch_start:return true;
    }
    return false;
}
}
// Historical diagnostic projection, not an independent revalidation of
// sensor calibration or freshness limits. Validate capture consistency;
// no cached fallback, values, actuator calls or health-to-permission mapping.
[[nodiscard]] inline std::optional<MockSensorHealthView> inspect_mock_sensor_health(
    MockSensorHealthCapture const& capture) noexcept {
    using namespace sensor_health_detail;
    auto const& raw=capture.raw;auto const& control=capture.control;
    auto const& ctx=raw.context;
    if(raw.status!=control.status||ctx.epoch!=control.context.epoch||
       ctx.evaluated_at!=control.context.evaluated_at)return {};
    switch(raw.status){
    case SnapshotStatus::configuration_invalid:
        if(ctx.epoch||ctx.evaluated_at)return {};
        break;
    case SnapshotStatus::clock_invalid:
        if(!ctx.epoch||ctx.evaluated_at)return {};
        break;
    case SnapshotStatus::incomplete_or_invalid:case SnapshotStatus::incoherent:
    case SnapshotStatus::coherent_mock:
        if(!ctx.epoch||!ctx.evaluated_at)return {};
        break;
    default:return {};
    }
    if(ctx.epoch&&(!ctx.epoch->mapping||!ctx.epoch->calibration||!ctx.epoch->timebase))return {};
    MockSensorHealthView out{raw.status,ctx,{}};
    unsigned valid_count=0;
    for(std::size_t i=0;i<raw.channels.size();++i){
        auto const& ch=raw.channels[i];auto const& filtered=control.channels[i];auto& view=out.channels[i];
        if(!known_quality(ch.status))return {};
        if(raw.status==SnapshotStatus::configuration_invalid&&
           (ch.status!=SampleStatus::configuration_invalid||ch.raw))return {};
        if(raw.status==SnapshotStatus::clock_invalid&&ch.status!=SampleStatus::clock_invalid)return {};
        if(ctx.evaluated_at&&(ch.status==SampleStatus::clock_invalid||ch.status==SampleStatus::configuration_invalid))return {};
        if(ch.status==SampleStatus::missing&&ch.raw)return {};
        view.quality=ch.status;
        if(ch.status==SampleStatus::valid){
            if(!ch.raw||ch.raw->acquisition!=Acquisition::valid)return {};
            ++valid_count;
        }
        if(ch.raw){
            auto const id=identity(*ch.raw);
            if(id.role!=(i==0?SensorRole::chamber:SensorRole::element)||!id.channel_id||
               !id.sequence||!id.cohort||!ctx.epoch||id.epoch!=*ctx.epoch)return {};
            view.last_raw=id;
            if(ctx.evaluated_at){
                if(id.observed_at>*ctx.evaluated_at)return {};
                view.raw_age=*ctx.evaluated_at-id.observed_at;
            }
        }
        if(raw.status!=SnapshotStatus::coherent_mock){
            if(filtered)return {};
            continue;
        }
        if(ch.status!=SampleStatus::valid||!view.last_raw||!filtered||
           identity(*filtered)!=*view.last_raw)return {};
        if(filtered->predecessor_sequence.has_value()!=filtered->predecessor_time.has_value())return {};
        if(filtered->predecessor_sequence){
            if(*filtered->predecessor_sequence==0||*filtered->predecessor_sequence>=filtered->sequence||
               filtered->sequence-*filtered->predecessor_sequence!=1||
               *filtered->predecessor_time>=filtered->observed_at)return {};
            view.predecessor_sequence=filtered->predecessor_sequence;
            view.predecessor_age=*ctx.evaluated_at-*filtered->predecessor_time;
        }
        view.filtered=identity(*filtered);
    }
    if((raw.status==SnapshotStatus::coherent_mock||raw.status==SnapshotStatus::incoherent)&&valid_count!=2)return {};
    if(raw.status==SnapshotStatus::incomplete_or_invalid&&valid_count==2)return {};
    if(raw.status==SnapshotStatus::coherent_mock&&
       out.channels[0].last_raw->cohort!=out.channels[1].last_raw->cohort)return {};
    if(out.channels[0].last_raw&&out.channels[1].last_raw&&
       out.channels[0].last_raw->channel_id==out.channels[1].last_raw->channel_id)return {};
    return out;
}
}
