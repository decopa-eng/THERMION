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
        for (auto& slot : slots_) {
            slot.status = SampleStatus::malformed;
            slot.previous.reset();
        }
        return SampleStatus::malformed;
    }
    auto& slot = slots_[*index];
    auto reject = [&slot](SampleStatus status) noexcept {
        slot.status = status;
        slot.previous.reset();
        return status;
    };
    auto const id = *index == 0 ? config_.chamber_id : config_.element_id;
    if (sample.channel_id != id) return reject(SampleStatus::identity_mismatch);
    if (!(sample.epoch == config_.epoch)) return reject(SampleStatus::epoch_mismatch);
    if (sample.sequence == 0 || sample.cohort == 0) return reject(SampleStatus::malformed);
    if (sample.observed_at > *now) return reject(SampleStatus::future_observation);
    if (epoch_start_ && sample.observed_at < *epoch_start_) return reject(SampleStatus::before_epoch_start);
    if (slot.last && (sample.sequence <= slot.last->sequence ||
                      sample.cohort <= slot.last->cohort ||
                      sample.observed_at <= slot.last->observed_at))
        return reject(SampleStatus::replay_or_order);
    // Keep structurally accepted raw observations, including acquisition faults.
    // Invalid deliveries never renew the previously accepted observation.
    auto next_status = classify(sample.acquisition);
    if (next_status == SampleStatus::valid && *now - sample.observed_at > config_.maximum_age)
        next_status = SampleStatus::stale;
    slot.previous.reset();
    // Only adjacent, still-fresh, accepted valid observations may participate.
    // All subtractions below follow the strict ordering checks above.
    if (next_status == SampleStatus::valid && slot.status == SampleStatus::valid &&
        slot.last && sample.sequence-slot.last->sequence == 1 &&
        sample.cohort-slot.last->cohort == 1 &&
        *now-slot.last->observed_at <= config_.maximum_age) {
        slot.previous = Predecessor{slot.last->sequence, slot.last->observed_at,
                                    slot.last->synthetic_value};
    }
    slot.last = sample;
    slot.status = next_status;
    return slot.status;
}
SampleStatus MockSensor::channel_status(std::size_t index, Tick now) const noexcept {
    auto const& slot = slots_[index];
    auto status = slot.status;
    if (status == SampleStatus::valid &&
        (!slot.last || now < slot.last->observed_at ||
         now - slot.last->observed_at > config_.maximum_age))
        status = SampleStatus::stale;
    return status;
}
SnapshotStatus MockSensor::evaluate_pair(std::optional<Tick> now, SnapshotContext& context,
                                         std::array<SampleStatus,2>& statuses) noexcept {
    if (!configured_) {
        statuses.fill(SampleStatus::configuration_invalid);
        return SnapshotStatus::configuration_invalid;
    }
    context.epoch = config_.epoch;
    if (!accept_time(now)) {
        statuses.fill(SampleStatus::clock_invalid);
        return SnapshotStatus::clock_invalid;
    }
    context.evaluated_at = now;
    for (std::size_t i=0; i<slots_.size(); ++i)
        statuses[i] = channel_status(i,*now);
    if (statuses[0] != SampleStatus::valid || statuses[1] != SampleStatus::valid)
        return SnapshotStatus::incomplete_or_invalid;
    // Valid status above proves both observations are present and fresh.
    auto const& a = *slots_[0].last;
    auto const& b = *slots_[1].last;
    auto const skew = a.observed_at >= b.observed_at ?
        a.observed_at-b.observed_at : b.observed_at-a.observed_at;
    return a.cohort == b.cohort && skew <= config_.maximum_skew ?
        SnapshotStatus::coherent_mock : SnapshotStatus::incoherent;
}
MockSnapshot MockSensor::snapshot(std::optional<Tick> now) noexcept {
    MockSnapshot out{};
    std::array<SampleStatus,2> statuses{};
    out.status = evaluate_pair(now,out.context,statuses);
    for (std::size_t i=0; i<slots_.size(); ++i) {
        out.channels[i].status = statuses[i];
        if (configured_) out.channels[i].raw = slots_[i].last;
    }
    return out;
}
MockControlSnapshot MockSensor::control_snapshot(std::optional<Tick> now) noexcept {
    MockControlSnapshot out{};
    std::array<SampleStatus,2> statuses{};
    out.status = evaluate_pair(now,out.context,statuses);
    if (out.status != SnapshotStatus::coherent_mock) return out;
    // Serialized ownership: no intervening submission or mutable borrowed view.
    // The control path need not materialize a full raw snapshot on its stack.
    for (std::size_t i=0; i<slots_.size(); ++i) {
        auto const& newest = *slots_[i].last;
        auto const& prior = slots_[i].previous;
        auto& c = out.channels[i].emplace();
        c.role = newest.role;
        c.channel_id = newest.channel_id;
        c.epoch = newest.epoch;
        c.sequence = newest.sequence;
        c.cohort = newest.cohort;
        c.observed_at = newest.observed_at;
        c.synthetic_mean = newest.synthetic_value;
        // Re-evaluate predecessor freshness at read time; never extend its age.
        if (prior && *now >= prior->time && *now-prior->time <= config_.maximum_age) {
            // In C++23 the signed right shift rounds toward negative infinity.
            // (a & b) + ((a ^ b) >> 1) is floor((a+b)/2), within int32.
            // Correct only negative odd sums to preserve truncation toward zero.
            auto const differing = newest.synthetic_value ^ prior->value;
            auto const floor_mean = (newest.synthetic_value & prior->value) + (differing >> 1);
            c.synthetic_mean = floor_mean + (floor_mean < 0 && (differing & 1) != 0);
            c.predecessor_sequence = prior->sequence;
            c.predecessor_time = prior->time;
        }
    }
    return out;
}
RestartStatus MockSensor::restart(SensorEpoch next, std::optional<Tick> now) noexcept {
    if (!configured_) return RestartStatus::configuration_invalid;
    if (!now) return RestartStatus::clock_invalid;
    if (next.timebase <= config_.epoch.timebase ||
        next.mapping < config_.epoch.mapping ||
        next.calibration < config_.epoch.calibration)
        return RestartStatus::invalid_epoch;
    // Explicit new timebase, never an automatic restart. Old queued observations
    // retain the old epoch and cannot refresh either channel.
    config_.epoch = next;
    slots_ = {};
    last_now_ = now;
    epoch_start_ = now;
    time_fault_ = false;
    return RestartStatus::restarted;
}
}
