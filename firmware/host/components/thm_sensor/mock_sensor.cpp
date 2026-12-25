#include "thm/mock_sensor.hpp"
namespace thm {
namespace {
[[nodiscard]] std::optional<std::size_t> index_of(SensorRole role) noexcept {
    switch (role) {
    case SensorRole::chamber: return 0;
    case SensorRole::element: return 1;
    }
    return std::nullopt;
}
[[nodiscard]] SampleStatus classify(Acquisition state) noexcept {
    switch(state) {
    case Acquisition::valid: return SampleStatus::valid;
    case Acquisition::open_circuit: return SampleStatus::open_circuit;
    case Acquisition::short_circuit: return SampleStatus::short_circuit;
    case Acquisition::acquisition_failure: return SampleStatus::acquisition_failure;
    case Acquisition::out_of_range: return SampleStatus::out_of_range;
    case Acquisition::conversion_failure: return SampleStatus::conversion_failure;
    }
    return SampleStatus::malformed;
}
}
MockSensor::MockSensor(MockSensorConfig config) noexcept
    : config_(config),
      configured_(config.chamber_id != 0 && config.element_id != 0 &&
          config.chamber_id != config.element_id && config.epoch.mapping != 0 &&
          config.epoch.calibration != 0 && config.epoch.timebase != 0) {}
bool MockSensor::accept_time(std::optional<Tick> now) noexcept {
    if (time_fault_) return false;
    if (!now || (last_now_ && *now < *last_now_)) {
        time_fault_ = true;
        return false;
    }
    last_now_ = now;
    return true;
}
SampleStatus MockSensor::submit(MockObservation const& sample, std::optional<Tick> now) noexcept {
    if (!configured_) return SampleStatus::configuration_invalid;
    if (!accept_time(now)) return SampleStatus::clock_invalid;
    auto const index = index_of(sample.role);
    if (!index) {
        for (auto& slot : slots_) slot.status = SampleStatus::malformed;
        return SampleStatus::malformed;
    }
    auto& slot = slots_[*index];
    auto reject = [&slot](SampleStatus status) noexcept {
        slot.status = status;
        return status;
    };
    auto const id = *index == 0 ? config_.chamber_id : config_.element_id;
    if (sample.channel_id != id) return reject(SampleStatus::identity_mismatch);
    if (!(sample.epoch == config_.epoch)) return reject(SampleStatus::epoch_mismatch);
    if (sample.sequence == 0 || sample.cohort == 0) return reject(SampleStatus::malformed);
    if (sample.observed_at > *now) return reject(SampleStatus::future_observation);
    if (slot.last && (sample.sequence <= slot.last->sequence ||
                      sample.cohort <= slot.last->cohort ||
                      sample.observed_at <= slot.last->observed_at))
        return reject(SampleStatus::replay_or_order);
    // Keep structurally accepted raw observations, including acquisition faults.
    // Invalid deliveries never renew the previously accepted observation.
    slot.last = sample;
    slot.status = classify(sample.acquisition);
    if (slot.status == SampleStatus::valid && *now - sample.observed_at > config_.maximum_age)
        slot.status = SampleStatus::stale;
    return slot.status;
}
ChannelView MockSensor::view(std::size_t index, Tick now) const noexcept {
    auto const& slot = slots_[index];
    auto status = slot.status;
    if (status == SampleStatus::valid &&
        (!slot.last || now < slot.last->observed_at ||
         now - slot.last->observed_at > config_.maximum_age))
        status = SampleStatus::stale;
    return {status, slot.last};
}
MockSnapshot MockSensor::snapshot(std::optional<Tick> now) noexcept {
    MockSnapshot out{};
    if (!configured_) {
        out.status = SnapshotStatus::configuration_invalid;
        for (auto& c : out.channels) c.status = SampleStatus::configuration_invalid;
        return out;
    }
    if (!accept_time(now)) {
        out.status = SnapshotStatus::clock_invalid;
        for (std::size_t i=0; i<slots_.size(); ++i)
            out.channels[i] = {SampleStatus::clock_invalid, slots_[i].last};
        return out;
    }
    out.channels = {view(0,*now), view(1,*now)};
    if (out.channels[0].status != SampleStatus::valid ||
        out.channels[1].status != SampleStatus::valid) return out;
    auto const& a = *out.channels[0].raw;
    auto const& b = *out.channels[1].raw;
    auto const skew = a.observed_at >= b.observed_at ?
        a.observed_at-b.observed_at : b.observed_at-a.observed_at;
    out.status = a.cohort == b.cohort && skew <= config_.maximum_skew ?
        SnapshotStatus::coherent_mock : SnapshotStatus::incoherent;
    return out;
}
}
