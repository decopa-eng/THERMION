#pragma once
#include "durable_local_service.hpp"
#include "thm/mock_sensor.hpp"
#include "thm/mock_safety.hpp"
#include "thm/mock_output_gate.hpp"
#include "thm/mock_regulation.hpp"
#include "thm/mock_heater.hpp"
#include "thm/mock_fan.hpp"
#include "thm/mock_diagnostics.hpp"
#include "thm/mock_local_ui.hpp"
#include "thm/mock_config.hpp"
#include "thm/mock_fault_journal.hpp"
#include "candidate_printer.hpp"
#include "thm/signed_image_verifier.hpp"
#include "thm/wifi_setup_owner.hpp"
#include "thm/api_mode_status_owner.hpp"
#include "ota_layout_policy.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
// First common non-actuating application root. No sensor input or hardware
// provider admitted here; unknown evidence must keep all modes inhibited.
// Configuration is explicitly supplied synthetic contract data, not
// a board profile or calibrated temperature limit. One serialized caller.
struct CandidateThermalView {
    thm::MockGateResult gate{};
    thm::NumericBoundaryResult regulation{};
    thm::HeaterIntentView heater{};
    thm::FanIntentView fan{};
};
// Separate synthetic preference and fault-history transactions; neither is
// the thermal configuration or a qualified physical NVS provider. Borrowed
// ports must outlive this serialized application.
struct CandidateLocalStorage {
    thm::ConfigStoragePort preferences{};
    thm::FaultStoragePort faults{};
    std::uint64_t fault_domain{};
};
// Maintenance preflight is a diagnostic snapshot, not a lease or grant.
// A verified image can still be refused by mode and safety.
struct CandidateMaintenanceView {
    bool image_verified{};
    bool mode_ready{};
    bool safety_clear{};
    bool physical_backend_admitted{}; // always false in this root
    bool ota_target_compatible{}; // diagnostic only; not maintenance admission
};
class StationCredentialSlot;
#ifdef ESP_PLATFORM
class NvsPrinterTrustAuthority;
enum class PeriodicPrinterProgress : std::uint8_t { waiting, pending, delivered, complete, refused };
#endif
// Borrowed local key authority, fixed at application construction. It must
// authenticate the device domain and exact selected durable profile before
// releasing a scoped key and retain authorization through the bounded call.
// No key is returned to an application caller or retained by this root.
struct WifiStoredCredentialSource {
    std::uint64_t domain{};
    void* context{};
    bool (*resolve)(void*,std::uint64_t,candidate::WifiProfileRecord,
        candidate::NetworkTick,std::array<std::uint8_t,32>&) noexcept{};
    [[nodiscard]] constexpr bool configured() const noexcept{return domain&&context&&resolve;}
    [[nodiscard]] constexpr bool empty() const noexcept{return !domain&&!context&&!resolve;}
};
// Borrowed profile transaction providers and optional local volatile
// credential input. All providers outlive the root, share one monotonic
// epoch and serialized owner. No implicit SDK setup or network ingress.
// A nonempty setup configuration requires explicit committed admission;
// the entirely empty configuration is the legacy loopback fixture lane.
struct CandidateWifiSetup {
    candidate::WifiSetupBackend backend{};
    candidate::WifiSetupApproval approval{};
    candidate::NetworkStatusPort network{};
    candidate::NetworkTick maximum_duration{};
    candidate::NetworkTick maximum_trial_age{}; // zero retains exact-tick policy
    StationCredentialSlot* local_credentials{};
    WifiStoredCredentialSource stored_credentials{};
#ifdef ESP_PLATFORM
    LanTlsTrustPort printer_tls_trust{}; // independently provisioned local authority
#endif
    candidate::WifiSetupLossWitness loss{}; // same bound event collector
};
// Local diagnostic states, not a new network admission or credential
// authority. Durable setup result is deliberately separate from live state.
enum class WifiConnectionState : std::uint8_t {
    unavailable, unconfigured, idle, testing, canceled, admitted, retired, uncertain, closed
};
// Result of one explicitly driven, non-actuating network owner turn.
// Optional progress is absent if that lane was not driven. A retired
// result never contains an earlier success from the same turn.
struct CandidateNetworkTurn {
    WifiConnectionState wifi{WifiConnectionState::unavailable};
    bool service_running{},service_active{};
    // Earliest known exclusive transaction/transport expiry; not a lease.
    std::optional<candidate::NetworkTick> cleanup_deadline{};
    std::optional<ChallengeTcpResult> signed_exchange{};
    std::optional<PrinterHttpProgress> printer_http{};
#ifdef ESP_PLATFORM
    std::optional<PeriodicPrinterProgress> periodic{};
    std::optional<candidate::NetworkTick> next_periodic_tick{};
#endif
    // An unconfigured root has no Wi-Fi admission. Only an already-owned
    // passive fixture transport requires monitoring there; an empty selected
    // root remains idle. Do not infer external-provider availability.
    [[nodiscard]] bool requires_wake() const noexcept {
        return wifi==WifiConnectionState::testing||wifi==WifiConnectionState::admitted||
            (wifi==WifiConnectionState::unconfigured&&
             (service_running||service_active||printer_http==PrinterHttpProgress::pending));
    }
    // Advisory absolute next owner wake, in the platform monotonic epoch.
    // Caller supplies a fresh tick and both positive cadences (active <=
    // monitor). No I/O, scheduling, lease or authorization. Monitor also
    // bounds observation latency during setup/idle; caller must wake on
    // explicit new work, STOP and external events independently of this
    // hint. Clamp to the earliest known cleanup deadline and periodic
    // due tick, including overdue deadlines. Empty on invalid input,
    // unrepresentable unconstrained wake or no live lane to monitor.
    [[nodiscard]] std::optional<candidate::NetworkTick> next_wake(
        std::optional<candidate::NetworkTick> now,candidate::NetworkTick active_interval,
        candidate::NetworkTick monitor_interval) const noexcept;
};
enum class WifiRestoreRecordState : std::uint8_t {
    refused, selection_unavailable, record_unavailable, empty_slot,
    malformed_or_foreign, older_header_unverified, future_header_unverified,
    conflicting_header_unverified, matching_header_unverified
};
// Current, unauthenticated printer advisory for the local display only.
// Missing fields are unknown, not idle or zero. No remote measurement
// timestamp, credential, chamber reading or control authority is exported.
struct CandidatePrinterDisplay {
    std::optional<candidate::pa::PrinterProvider> provider{};
    std::optional<candidate::pa::PrinterActivity> activity{};
    std::optional<std::uint16_t> progress_permille{};
};
// Local display composition, not a device framebuffer or a control port.
struct CandidateLocalDisplay {
    bool enabled{};
    thm::LocalDisplay history{};
    WifiConnectionState wifi{WifiConnectionState::unavailable};
    CandidatePrinterDisplay printer{};
};
class CandidateApplication final {
    thm::MockSensor sensor_;
    thm::MockSafety safety_;
    thm::MockModes modes_;
    candidate::ApiModeStatusOwner status_;
    DurableLocalService service_;
    const std::uint64_t config_;
    const thm::SensorEpoch epoch_;
    std::optional<thm::Tick> cycle_tick_{};
    thm::MockSafetyDecision decision_{};
    thm::MockOutputGate gate_;
    thm::MockRegulationBoundary regulation_;
    thm::MockHeater heater_;
    thm::MockFan fan_;
    CandidateThermalView thermal_{};
    std::optional<thm::Tick> diagnostic_tick_{};
    thm::MockDiagnostics diagnostics_;
    thm::MockLocalUi local_ui_;
    thm::MockConfig preferences_;
    thm::MockFaultJournal faults_;
    CandidatePrinter printer_;
    std::optional<candidate::SignedImageView> image_view_{};
    candidate::SignedImageVerifier image_verifier_;
    const OtaTargetInspectionPort ota_target_;
    candidate::WifiSetupOwner wifi_setup_;
    const candidate::NetworkStatusPort wifi_network_;
    StationCredentialSlot* const wifi_credentials_;
    const WifiStoredCredentialSource wifi_stored_credentials_;
    const bool wifi_configured_;
#ifdef ESP_PLATFORM
    const LanTlsTrustPort printer_tls_trust_;
    struct PrinterSchedule {
        enum class State : std::uint8_t { idle, waiting, pending, complete, retired };
        State state{State::idle};
        NvsPrinterTrustAuthority* authority{};
        LanTlsEndpoint endpoint{};
        std::array<char,64> name{};
        std::span<unsigned char const> ca{};
        TlsWallTimePort wall{};
        candidate::SessionToken token{};
        candidate::NetworkTick last{},deadline{},due{},interval{};
        unsigned remaining{};
        bool replacement{};
    } printer_schedule_{};
    void retire_printer_schedule(bool complete=false) noexcept;
#endif
    candidate::WifiSetupResult wifi_state_{candidate::WifiSetupResult::refused};
    std::uint64_t wifi_sequence_{};
    // Mirror the exact approved trial deadline only while testing. Keep
    // the previously qualified WifiSetupOwner source and ABI unchanged.
    candidate::NetworkTick wifi_setup_deadline_{};
    bool network_used_{},wifi_network_retired_{};
    [[nodiscard]] bool manual_printer_allowed() const noexcept {
#ifdef ESP_PLATFORM
        return printer_schedule_.state==PrinterSchedule::State::idle;
#else
        return true;
#endif
    }
    [[nodiscard]] bool display_enabled_raw() noexcept;
    [[nodiscard]] thm::LocalDisplay display_history_raw() noexcept;
    [[nodiscard]] WifiConnectionState wifi_connection_raw() noexcept;
    [[nodiscard]] bool network_allowed() const noexcept;
    [[nodiscard]] bool network_source_allowed(candidate::NetworkStatusPort) noexcept;
    [[nodiscard]] std::optional<candidate::NetworkStatus> confirmed_network(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] std::optional<candidate::NetworkStatus> observe_confirmed_network() noexcept;
    // Only at a serialized root boundary, after nested consumer callbacks.
    void retire_network_consumers() noexcept;
    [[nodiscard]] bool retire_if_network_lost() noexcept;
    [[nodiscard]] candidate::NetworkStatusPort admitted_network(candidate::NetworkStatusPort) noexcept;
    void capture_wifi(candidate::WifiSetupResult) noexcept;
    [[nodiscard]] bool wifi_setup_allowed(bool) const noexcept;
    [[nodiscard]] candidate::WifiSetupResult begin_wifi_raw(std::uint64_t,std::uint64_t,std::uint64_t,candidate::NetworkTick,bool restore=false) noexcept;
    [[nodiscard]] candidate::WifiSetupResult local_wifi_raw(std::uint64_t,std::uint64_t,std::uint64_t,
        candidate::NetworkTick,std::span<std::uint8_t const>,std::span<std::uint8_t const>,bool,bool) noexcept;
    [[nodiscard]] candidate::WifiSetupResult stored_wifi_raw(std::uint64_t,
        std::optional<candidate::WifiProfileRecord>,candidate::NetworkTick,bool) noexcept;
    void record_diagnostic(thm::DiagnosticSignal signal) noexcept;
    [[nodiscard]] thm::MockGateIdentity identity() const noexcept;
    bool busy_{},closed_{};
    // Same denial-chain implementation for normal mock refresh and the
    // selected unconfigured startup. Only the selected composition may
    // bypass the disabled API status capture; no new public authority.
    friend class SelectedRuntimeRoot;
    void observe_safety(std::optional<thm::Tick>) noexcept;
    [[nodiscard]] bool evaluate_thermal_denial(std::optional<thm::Tick>) noexcept;
    [[nodiscard]] bool observe_unconfigured_thermal() noexcept;
    [[nodiscard]] bool unconfigured_thermal_denial_observed() const noexcept;
    [[nodiscard]] bool refresh() noexcept;
    [[nodiscard]] std::optional<candidate::VerifiedTransfer> inspect_image_raw(candidate::SignedImageView) noexcept;
    void stop_raw() noexcept;
public:
    // Synchronously copy configuration values into owned members; do not
    // retain references to the argument aggregates. Borrowed provider
    // contexts retain their existing lifetime requirements.
    CandidateApplication(thm::MockSafetyConfig const& config,thm::NumericMockConfig const& numeric,
        candidate::NetworkTick status_age,std::uint64_t diagnostic_session,
        CandidateLocalStorage const& storage={},candidate::ImageTrustPolicy const& image_policy={},
        CandidateWifiSetup const& wifi={},OtaTargetInspectionPort const& ota_target={}) noexcept;
    ~CandidateApplication();
    CandidateApplication(CandidateApplication const&)=delete;
    CandidateApplication& operator=(CandidateApplication const&)=delete;
    [[nodiscard]] bool open_existing(std::string_view,std::string_view,candidate::AuthKey,
        candidate::AuthKey,CheckpointAnchorPort) noexcept;
    [[nodiscard]] std::optional<std::uint64_t> generation() noexcept;
    [[nodiscard]] bool install_package(std::span<std::uint8_t const>,std::uint64_t,bool) noexcept;
    [[nodiscard]] bool revoke(std::uint64_t,bool) noexcept;
    [[nodiscard]] bool start(candidate::NetworkStatusPort,candidate::NetworkTick ttl,
        candidate::NetworkTick expiry,candidate::AuthKey client_seed,candidate::AuthKey server_seed,
        EntropyAuthorityPort={}) noexcept;
    [[nodiscard]] bool begin_for(candidate::ApiOperation,std::uint64_t mode_generation,
        candidate::NetworkTick duration,bool local_approval) noexcept;
    [[nodiscard]] ChallengeTcpResult step() noexcept;
    [[nodiscard]] bool poll_idle() noexcept;
    [[nodiscard]] thm::ModeView mode() const noexcept{return modes_.view();}
    [[nodiscard]] thm::MockSafetyDecision safety() const noexcept{return decision_;}
    // Diagnostic results only. No permit or physical actuator state.
    [[nodiscard]] CandidateThermalView thermal() const noexcept{return thermal_;}
    // Serialized owner observation only; not a permit or a thread-safe lock.
    [[nodiscard]] bool owner_available() const noexcept{return !busy_&&!closed_;}
    [[nodiscard]] bool running() const noexcept{return owner_available()&&service_.running();}
    [[nodiscard]] bool active() const noexcept{return owner_available()&&service_.active();}
    // Explicit synthetic local STOP; no heat/fan intent port is admitted.
    [[nodiscard]] thm::LocalStopStatus local_stop() noexcept;
    [[nodiscard]] thm::LocalDisplay local_display() noexcept;
    // Same confirmed display preference gates both projections. No
    // exported network port, credential inspection or physical status.
    [[nodiscard]] CandidateLocalDisplay local_dashboard() noexcept;
    // Explicit preference transaction and historical fault observation. No
    // automatic persistence, clearing, boot rearm or thermal reconfiguration.
    [[nodiscard]] thm::ConfigOutcome reload_preferences() noexcept;
    [[nodiscard]] thm::ConfigOutcome update_preferences(thm::ConfigUpdate request) noexcept;
    [[nodiscard]] thm::FaultRestoreView restore_fault_history() noexcept;
    [[nodiscard]] thm::FaultJournalOutcome record_fault_history(bool local_approval) noexcept;
    // Passive printer reports are a separate observation lane. No command,
    // local mode, thermal or physical authority; STOP needs no printer I/O.
    [[nodiscard]] bool select_printer(candidate::NetworkStatusPort,candidate::pa::AdvisoryConfig,
        std::string_view serial={},candidate::SnapmakerProfile=candidate::SnapmakerProfile::unconfirmed) noexcept;
    [[nodiscard]] bool begin_printer(candidate::NetworkIdentity,std::uint64_t,candidate::NetworkTick) noexcept;
    [[nodiscard]] bool submit_printer(candidate::SessionToken,std::span<std::uint8_t const>,candidate::NetworkTick) noexcept;
    [[nodiscard]] candidate::NativeAdvisory printer_view() noexcept;
    [[nodiscard]] bool begin_printer_http(OwnedStream&&,candidate::SessionToken,candidate::NetworkTick duration,
        std::string_view snapmaker_token={}) noexcept;
    // Explicit approved loopback port; optional synthetic Snapmaker token
    // only for that provider. Caller wipes its input. No external address,
    // persistence or automatic retry. One deadline covers connect and reply.
    [[nodiscard]] bool begin_local_printer_http(std::uint16_t,candidate::SessionToken,
        candidate::NetworkTick duration,bool local_approval,std::string_view snapmaker_token={}) noexcept;
#ifdef ESP_PLATFORM
    // Approved local TLS status operation. CA bytes are immutable and
    // wall-time witness is borrowed for the pending operation lifetime.
    [[nodiscard]] bool begin_local_printer_tls(std::uint16_t,std::string_view,std::span<unsigned char const>,
        TlsWallTimePort,candidate::SessionToken,candidate::NetworkTick duration,bool local_approval) noexcept;
    // Private IPv4 only; committed network and construction-bound trust
    // authority required. No credentials, discovery or printer commands.
    [[nodiscard]] bool begin_lan_printer_tls(LanTlsEndpoint,std::string_view,std::span<unsigned char const>,
        TlsWallTimePort,candidate::SessionToken,candidate::NetworkTick duration,bool local_approval) noexcept;
    // Explicit bounded local run, single serialized owner. The authority,
    // immutable CA and wall-time witness must outlive the root. A normal
    // completion allows a locally approved strictly newer session. No
    // task, timer, implicit reconnect, retry or printer command.
    [[nodiscard]] bool start_periodic_printer(NvsPrinterTrustAuthority&,LanTlsEndpoint,std::string_view,
        std::span<unsigned char const>,TlsWallTimePort,candidate::SessionToken,
        candidate::NetworkTick interval,candidate::NetworkTick duration,unsigned count,bool local_approval) noexcept;
    [[nodiscard]] PeriodicPrinterProgress poll_periodic_printer() noexcept;
    [[nodiscard]] std::optional<candidate::NetworkTick> next_printer_poll_tick() const noexcept;
#endif
    [[nodiscard]] PrinterHttpProgress step_printer_http() noexcept;
    // Explicit local inspection of a complete immutable candidate. A pass
    // confirms only the signed bytes against the construction-time policy;
    // it is not maintenance authority, a lease, or an update command.
    [[nodiscard]] bool inspect_update(candidate::SignedImageView image,bool local_approval) noexcept;
    [[nodiscard]] CandidateMaintenanceView maintenance_preflight(candidate::SignedImageView image,bool local_approval) noexcept;
    // Setup is a pre-network-use transaction. Once a printer or service
    // has been admitted, or a committed network has been observed lost,
    // require a new application lifetime for profile changes. Testing,
    // canceled or uncertain setup blocks both network lanes until a new
    // explicitly confirmed setup (uncertainty and observed loss are terminal).
    [[nodiscard]] candidate::WifiSetupResult begin_wifi_setup(std::uint64_t sequence,
        std::uint64_t expected_generation,std::uint64_t profile,candidate::NetworkTick duration,bool local_approval) noexcept;
    // Local synchronous input only. Caller owns and must wipe original
    // buffers. Never retain spans or leave unused credentials in the slot.
    // With a bound local slot the raw begin path is unavailable.
    [[nodiscard]] candidate::WifiSetupResult begin_local_wifi_setup(std::uint64_t sequence,
        std::uint64_t expected_generation,std::uint64_t profile,candidate::NetworkTick duration,
        std::span<std::uint8_t const> ssid,std::span<std::uint8_t const> password,bool local_approval) noexcept;
    // Fresh boot, exact stored profile, freshly entered credentials and
    // independent start/commit approval. No automatic reconnection.
    [[nodiscard]] candidate::WifiSetupResult begin_local_wifi_restore(std::uint64_t sequence,
        std::uint64_t expected_generation,std::uint64_t profile,candidate::NetworkTick duration,
        std::span<std::uint8_t const> ssid,std::span<std::uint8_t const> password,bool local_approval) noexcept;
    // Existing encrypted record and construction-bound local key source.
    // The caller cannot substitute a device domain or raw key.
    [[nodiscard]] candidate::WifiSetupResult begin_stored_wifi_restore(std::uint64_t sequence,
        std::uint64_t expected_generation,std::uint64_t profile,candidate::NetworkTick duration,
        bool local_approval) noexcept;
    // Resolve the current durable selection locally, without requiring
    // the caller to know profile identifiers. Still a fresh approved trial.
    [[nodiscard]] candidate::WifiSetupResult begin_selected_wifi_restore(std::uint64_t sequence,
        candidate::NetworkTick duration,bool local_approval) noexcept;
    [[nodiscard]] candidate::WifiSetupResult confirm_wifi_setup(std::uint64_t sequence,bool local_approval) noexcept;
    [[nodiscard]] candidate::WifiSetupResult poll_wifi_setup() noexcept;
    [[nodiscard]] candidate::WifiSetupResult cancel_wifi_setup(std::uint64_t sequence) noexcept;
    [[nodiscard]] candidate::WifiSetupResult wifi_setup_state() const noexcept{return wifi_state_;}
    // Local display can distinguish historical commit from live admission.
    // A healthy observation does not export a port or consume setup
    // eligibility; observed loss is terminal even before first use.
    [[nodiscard]] WifiConnectionState wifi_connection_state() noexcept;
    // Explicit cooperative owner turn, independent of display preferences.
    // Poll an existing setup trial for expiry/cleanup, never confirm it.
    // Otherwise sample the admitted network and drive at most one step
    // per existing consumer. Never start/retry an operation. Caller owns
    // scheduling; no wait, task, new radio start or thermal authority.
    [[nodiscard]] CandidateNetworkTurn poll_network_turn() noexcept;
    // Explicit local storage inspection only. Never releases a key,
    // decrypts, changes storage or starts radio. Matching header is NOT
    // authentication; inspection cannot authorize a restore or repair.
    [[nodiscard]] WifiRestoreRecordState inspect_wifi_restore(bool local_approval) noexcept;
    // Borrowed revocable port, never the raw collector. Export consumes
    // pre-network-use setup eligibility. Caller must not outlive this root.
    [[nodiscard]] candidate::NetworkStatusPort wifi_network_port() noexcept;
    // Explicit local recovery boundary after an already observed sticky
    // loss. Close every root service and retire all borrowed ports while
    // keeping this object's storage alive. Does not stop/restart radio,
    // release lifecycle ownership or authorize a fresh boot.
    [[nodiscard]] bool prepare_network_recovery(bool local_approval) noexcept;
    void stop() noexcept;
    void close() noexcept;
};
}
#endif
