#pragma once
#include "thm/config_contracts.hpp"
namespace thm {
// Last confirmed synthetic preference record, not an immutable lease against
// external storage mutation, physical calibration, or operating permission.
struct MockValidatedConfigPort {
    void const* context{};
    std::optional<MockConfigRecord> (*read)(void const*) noexcept{};
    [[nodiscard]] std::optional<MockConfigRecord> current() const noexcept {
        return context&&read?read(context):std::nullopt;
    }
};
[[nodiscard]] constexpr bool valid_mock_config_record(MockConfigRecord const& r) noexcept {
    return r.schema==mock_config_schema&&r.generation!=0&&
           r.preferences.detail_level<=3&&
           (r.preferences.display_enabled||r.preferences.detail_level==0);
}
// Compare independently supplied context identity with confirmed owner state.
// Do not replace a stale generation with the latest generation. Zero is the
// existing invalid-configuration sentinel in the consuming host owners.
[[nodiscard]] inline std::uint64_t matched_mock_config_generation(
    MockValidatedConfigPort port,std::uint64_t context_generation) noexcept {
    auto const r=port.current();
    return r&&valid_mock_config_record(*r)&&r->generation==context_generation?
        context_generation:0;
}
}
