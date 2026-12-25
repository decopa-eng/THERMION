#include "thm/mock_config.hpp"
#include <limits>
namespace thm {
namespace {
constexpr bool valid(MockPreferences p) noexcept {
    // Fixture levels only. No product range or display capability selected.
    return p.detail_level<=3 && (p.display_enabled || p.detail_level==0);
}
constexpr bool valid(MockConfigRecord const& r) noexcept {
    return r.schema==mock_config_schema && r.generation!=0 && valid(r.preferences);
}
constexpr bool matches(ConfigRead const& read,MockConfigRecord const& expected) noexcept {
    return read.status==ConfigReadStatus::record && read.value && *read.value==expected;
}
}
ConfigOutcome MockConfig::outcome(ConfigStatus status,bool accepted,bool requested) const noexcept {
    return {status,accepted,requested,current_};
}
ConfigOutcome MockConfig::reload() noexcept {
    current_.reset();
    if(!storage_.valid()) return outcome(ConfigStatus::unavailable);
    auto const read=storage_.read(storage_.context);
    if(read.status!=ConfigReadStatus::record)
        return outcome(read.status==ConfigReadStatus::corrupt || read.value?
                       ConfigStatus::invalid_record:ConfigStatus::unavailable);
    if(!read.value || !valid(*read.value) ||
       (watermark_ && (read.value->generation<watermark_->generation ||
        (read.value->generation==watermark_->generation && *read.value!=*watermark_))))
        return outcome(ConfigStatus::invalid_record);
    current_=read.value;
    watermark_=current_;
    return outcome(ConfigStatus::loaded);
}
ConfigOutcome MockConfig::update(ConfigUpdate const& request) noexcept {
    if(!request.authorized) return outcome(ConfigStatus::unauthorized);
    if(!current_ || !storage_.valid()) return outcome(ConfigStatus::unavailable);
    auto const prior=*current_;
    if(request.expected_generation!=prior.generation)
        return outcome(ConfigStatus::stale_generation);
    if(!valid(request.preferences)) return outcome(ConfigStatus::invalid_preferences);
    if(request.preferences==prior.preferences) {
        // A no-op must not claim confirmation from stale cached state.
        if(!matches(storage_.read(storage_.context),prior)) {
            current_.reset();
            return outcome(ConfigStatus::uncertain);
        }
        return outcome(ConfigStatus::unchanged,true);
    }
    if(prior.generation==std::numeric_limits<std::uint64_t>::max())
        return outcome(ConfigStatus::exhausted);
    auto const next=MockConfigRecord{mock_config_schema,prior.generation+1,request.preferences};
    // Compare entire prior record at the fixture transaction boundary.
    current_.reset();
    auto const result=storage_.commit(storage_.context,prior,next);
    // Always perform exactly one fresh read, including unknown outcomes.
    // Only the outcome-specific complete record can establish confirmation.
    // Keep both comparison records as local copies across the callback.
    auto const committed=result==ConfigCommit::committed;
    auto const& expected=committed?next:prior;
    auto const confirmed=matches(storage_.read(storage_.context),expected);
    if(confirmed) {
        if(committed) {
            current_=expected;
            watermark_=expected;
            return outcome(ConfigStatus::committed,true,true);
        }
        if(result==ConfigCommit::not_committed) {
            current_=expected;
            return outcome(ConfigStatus::not_committed,true,true);
        }
    }
    // Unknown, contradictory or unconfirmed outcome: no advertised current
    // record until an explicit reload. Never silently erase or retry.
    return outcome(ConfigStatus::uncertain,true,true);
}
}
