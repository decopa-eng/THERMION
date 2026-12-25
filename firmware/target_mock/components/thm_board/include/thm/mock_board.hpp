#pragma once
#include "thm/contracts.hpp"
namespace thm {
// Explicitly unresolved physical identity; no pin numbers or resource claims.
enum class BoardDisposition : std::uint8_t { unqualified };
struct BoardView {
    BoardDisposition disposition{BoardDisposition::unqualified};
    std::optional<std::uint64_t> qualified_revision{};
    bool resources_admitted{};
};
class MockBoard final {
public:
    [[nodiscard]] BoardView observe() const noexcept;
};
}
