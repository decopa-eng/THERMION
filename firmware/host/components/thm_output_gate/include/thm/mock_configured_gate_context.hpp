#pragma once
#include "thm/gate_contracts.hpp"
#include "thm/gate_config_contracts.hpp"
namespace thm {
// Host-only composition of two serialized, borrowed observations. Reject
// disagreement, never rewrite a safety/context generation to match config.
// The actual gate observes absence and retires authority on any rejection.
// Owners and adapter must outlive the gate; no reentrant provider mutation.
class MockConfiguredGateContext final {
    MockGatePort upstream_;
    MockGateConfigPort config_;
    [[nodiscard]] std::optional<MockGateContext> current() const noexcept {
        auto const ctx=upstream_.current();
        auto const cfg=config_.current();
        if(!ctx||!cfg||cfg->schema!=mock_config_schema||cfg->generation==0||
           cfg->preferences.detail_level>3||
           (!cfg->preferences.display_enabled&&cfg->preferences.detail_level!=0)||
           ctx->identity.config!=cfg->generation)return {};
        return ctx;
    }
public:
    MockConfiguredGateContext(MockGatePort upstream,MockGateConfigPort config) noexcept
        :upstream_(upstream),config_(config){}
    MockConfiguredGateContext(MockConfiguredGateContext const&)=delete;
    MockConfiguredGateContext& operator=(MockConfiguredGateContext const&)=delete;
    [[nodiscard]] MockGatePort port() const& noexcept {
        return {this,[](void const* p) noexcept {
            return static_cast<MockConfiguredGateContext const*>(p)->current();
        }};
    }
    MockGatePort port() const&&=delete;
};
}
