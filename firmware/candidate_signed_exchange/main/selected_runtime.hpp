#pragma once
#include "network_owner_loop.hpp"
#include "thm/mock_board.hpp"
#include "thm/mock_hal.hpp"
#include "selected_status.hpp"
#include "selected_application.hpp"
#include <cstdio>
#include <memory>
#include <type_traits>
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
template<class Root> class SdkNetworkOwnerLoop;
// First selected runtime profile: deliberately no board configuration,
// persisted credential, storage, radio, sensor or output provider. The
// narrow facade cannot start a network operation or grant physical I/O.
// Do not use the empty Wi-Fi configuration as a product admission.
class SelectedRuntimeRoot final {
    thm::MockBoard board_{};
    thm::MockHal hal_{board_};
    // Immutable unconfigured inputs, not a physical board profile. Avoid
    // materializing large default argument aggregates on the boot stack.
    // CandidateApplication copies values synchronously, never retains these
    // references as configuration authority.
    inline static constexpr thm::MockSafetyConfig safety_config_{};
    inline static constexpr thm::NumericMockConfig numeric_config_{};
    inline static constexpr CandidateLocalStorage storage_config_{};
    inline static constexpr candidate::ImageTrustPolicy image_config_{};
    inline static constexpr CandidateWifiSetup wifi_config_{};
    inline static constexpr OtaTargetInspectionPort ota_config_{};
    CandidateApplication root_{safety_config_,numeric_config_,0,1,
        storage_config_,image_config_,wifi_config_,ota_config_};
    bool denial_seen_{}; // provenance only; never grants current evidence
public:
    SelectedRuntimeRoot() noexcept=default;
    SelectedRuntimeRoot(SelectedRuntimeRoot const&)=delete;
    SelectedRuntimeRoot& operator=(SelectedRuntimeRoot const&)=delete;
    [[nodiscard]] CandidateNetworkTurn poll_network_turn() noexcept{return root_.poll_network_turn();}
    [[nodiscard]] thm::LocalStopStatus local_stop() noexcept{return root_.local_stop();}
    [[nodiscard]] CandidateLocalDisplay local_dashboard() noexcept{return root_.local_dashboard();}
    void close() noexcept{root_.close();}
    // Trusted serialized local caller only. The existing static preview
    // contains no device data, credentials or controls. This plan cannot
    // confer network admission, open a socket or start a transfer.
    [[nodiscard]] thm::WebPreviewPlan local_web_preview(bool local_approval,
        thm::WebMethod method,bool encoding_present,std::string_view encoding) const noexcept {
        const auto admitted=local_approval&&selected_status(*this)==SelectedStatus::mock_denial_observed;
        return thm::plan_web_preview({admitted?thm::WebAdmission::admitted:thm::WebAdmission::denied,
            method,thm::WebRoute::preview,encoding_present,encoding});
    }
private:
    template<class Owner,class Method>
    [[nodiscard]] SelectedStatusDelivery deliver_local_status(Owner& owner,bool local_approval,
        std::uint64_t id,Method&& method,SelectedStatusSink sink) noexcept {
        using D=SelectedStatusDelivery;
        auto result=D::refused;
        (void)owner.consume_local_read(*this,id,[&]() noexcept {
            if(!local_approval)return;
            const auto state=selected_status(*this);
            if(!selected_status_report(state))return;
            const SelectedStatusResponse response(state,method(),true);
            // Sink failure is not retryable. Never report a contradictory
            // root disposition as successful local publication.
            result=sink(response)&&selected_status(*this)==state?D::delivered:D::sink_failed;
        });
        // Close only after leaving the non-reentrant owner consumer.
        if(result==D::sink_failed)close();
        return result;
    }
public:
    // Exact owner identity plus explicit grant; construct and expose the
    // representation only within its synchronous guarded sink invocation.
    // The compact result exposes delivery disposition, not status content.
    template<class Owner> requires (
#ifdef ESP_PLATFORM
        std::is_same_v<Owner,SdkNetworkOwnerLoop<SelectedRuntimeRoot>>
#else
        std::is_same_v<Owner,NetworkOwnerLoop<SelectedRuntimeRoot>>
#endif
        )
    [[nodiscard]] SelectedStatusDelivery local_status_api(Owner& owner,bool local_approval,
        WebMethod method,std::uint64_t id,SelectedStatusSink sink) noexcept {
        return deliver_local_status(owner,local_approval,id,[&]() noexcept{return method;},sink);
    }
    // Exact complete envelope only, not a listening route. Malformed and
    // unsupported requests consume the same grant; no pre-admission parsing.
    template<class Owner> requires requires(SelectedRuntimeRoot& self,Owner& owner) {
        self.local_status_api(owner,true,WebMethod::get,1,SelectedStatusSink{});
    }
    [[nodiscard]] SelectedStatusDelivery local_status_request(Owner& owner,bool local_approval,
        std::string_view wire,std::uint64_t id,SelectedStatusSink sink) noexcept {
        return deliver_local_status(owner,local_approval,id,[&]() noexcept{
            return selected_status_request_method(wire);
        },sink);
    }
    // Metadata only, from the exact same one-shot owner grant. An unavailable
    // live witness produces a truthful denial, never a reusable preview plan.
    template<class Owner> requires requires(SelectedRuntimeRoot& self,Owner& owner) {
        self.local_status_api(owner,true,WebMethod::get,1,SelectedStatusSink{});
    }
    [[nodiscard]] SelectedStatusDelivery local_preview_metadata(Owner& owner,WebMethod method,
        SelectedPreviewEncoding encoding,std::uint64_t id,SelectedPreviewSink sink) noexcept {
        using D=SelectedStatusDelivery;
        if((method!=WebMethod::get&&method!=WebMethod::head)||!selected_preview_encoding_valid(encoding))
            return D::refused;
        auto result=D::refused;
        (void)owner.consume_local_read(*this,id,[&]() noexcept {
            const auto state=selected_status(*this);
            if(!selected_status_report(state))return;
            const auto plan=local_web_preview(true,method,encoding!=SelectedPreviewEncoding::absent,
                encoding==SelectedPreviewEncoding::gzip?"gzip":encoding==SelectedPreviewEncoding::identity?"identity": "");
            const SelectedPreviewMetadata metadata(plan,method,state);
            result=sink(metadata)&&selected_status(*this)==state?D::delivered:D::sink_failed;
        });
        if(result==D::sink_failed)close();
        return result;
    }
    // Reuse the qualified unavailable-provider implementations. This is
    // a negative admission check, not board detection or electrical proof.
    // No raw input is forwarded, even if an inconsistent provider appears.
    [[nodiscard]] bool providers_unavailable() const noexcept {
        {
            const auto board=board_.observe();
            if(board.disposition!=thm::BoardDisposition::unqualified||
               board.qualified_revision||board.resources_admitted)return false;
        }
        // Separate full expressions so large observation temporaries
        // need not remain live across subsequent negative probes.
        if(hal_.raw(thm::SensorRole::chamber))return false;
        if(hal_.raw(thm::SensorRole::element))return false;
        if(hal_.local_input())return false;
        if(hal_.input_available()||hal_.indicator_available())return false;
        return hal_.feedback()==thm::MockEvidence::unknown;
    }
    [[nodiscard]] bool initialize_thermal_denial() noexcept {
        const bool observed=owner_available()&&inhibited()&&root_.observe_unconfigured_thermal();
        if(observed)denial_seen_=true;
        return observed;
    }
    // Actual diagnostic denial, distinct from a default-initialized view.
    [[nodiscard]] bool thermal_denial_observed() const noexcept {
        return owner_available()&&root_.unconfigured_thermal_denial_observed();
    }
    [[nodiscard]] bool thermal_denial_seen() const noexcept{return denial_seen_;}
    [[nodiscard]] bool owner_available() const noexcept{return root_.owner_available();}
    [[nodiscard]] bool inhibited() const noexcept {
        const auto mode=root_.mode();
        return mode.stop_asserted()&&!mode.ready&&!root_.running()&&!root_.active();
    }
};
// Actual selected presentation reports metadata only, not HTTP availability.
[[nodiscard]] inline std::optional<std::size_t> selected_web_preview_size(
    SelectedRuntimeRoot const& root) noexcept {
    const auto plan=root.local_web_preview(true,thm::WebMethod::head,false,{});
    if(plan.status()!=200||plan.send_body()||!plan.content_length()||
       plan.content_encoding()!="gzip"||plan.cache_control()!="no-store")return {};
    return plan.content_length();
}
// Actual selected diagnostic sink shared by target and SDK Linux.
// No network transport, physical display or delivery acknowledgement.
// A buffered or previously latched stream error must not masquerade as
// successful publication. Do not clear the stream's error indicator here.
// Only used in the inhibited local owner, never a control deadline.
[[nodiscard]] inline bool selected_runtime_write_local_screen(SelectedLocalScreen const& screen) noexcept {
    return screen.page&&std::printf("THERMION_SELECTED_LOCAL_PANEL page=%s %s %s %s %s\n",
        screen.page,screen.first,screen.second,screen.third,screen.fourth)>=0;
}
[[nodiscard]] inline bool selected_runtime_publish_local_panel(SelectedRuntimeRoot const& root,
    SelectedLocalPanel const& panel,SelectedStatus state) noexcept {
    // Retain the existing fixture-only panel sink.
    if(std::ferror(stdout)||selected_status(root)!=state)return false;
    return selected_runtime_write_local_screen(panel.screen(state));
}
[[nodiscard]] inline bool selected_runtime_write_connectivity(SelectedConnectivityReadiness const& view) noexcept {
    return view.wifi&&std::printf("THERMION_SELECTED_CONNECTIVITY wifi=%s transport=%s api=%s trust=%s printer=%s advisory=%s\n",
        view.wifi,view.transport,view.api,view.trust,view.printer,view.advisory)>=0;
}
[[nodiscard]] inline bool selected_runtime_publish(SelectedRuntimeRoot const& root,
    char const* report) noexcept {
    // Only the exact internally owned report token may reach stdout.
    if(report!=selected_runtime_boot_report&&report!=selected_runtime_unavailable_report&&
       report!=selected_runtime_stale_report)return false;
    if(std::ferror(stdout))return false;
    const auto state=selected_status(root);
    const auto view=selected_application_view(state);
    if(report!=view.report||!view.local.page)return false;
    if(!view.static_preview){
        return std::puts(report)>=0&&
            std::puts("THERMION_SELECTED_WEB preview=unavailable transport=unavailable")>=0&&
            selected_status(root)==state&&selected_runtime_write_local_screen(view.local)&&
            selected_runtime_write_connectivity(view.connectivity)&&std::fflush(stdout)==0&&!std::ferror(stdout);
    }
    const auto bytes=selected_web_preview_size(root);
    if(!bytes)return false;
    return std::puts(report)>=0&&
        std::printf("THERMION_SELECTED_WEB preview=static_only transport=unavailable gzip_bytes=%zu\n",*bytes)>=0&&
        selected_status(root)==state&&selected_runtime_write_local_screen(view.local)&&
            selected_runtime_write_connectivity(view.connectivity)&&std::fflush(stdout)==0&&!std::ferror(stdout);
}
// One bounded manifest publication after the actual boot/steady handoff.
// Static capability scope, not a new live status snapshot or an authority.
// A retired, contradictory or failed sink cannot publish success.
[[nodiscard,gnu::noinline]] inline bool selected_runtime_publish_application(SelectedRuntimeRoot const& root) noexcept {
    if(std::ferror(stdout)||selected_status(root)!=SelectedStatus::mock_denial_observed)return false;
    if(std::printf("THERMION_SELECTED_APPLICATION profile=%s manifest_schema=%u status_schema=%u\n",
        selected_application_profile.data(),selected_application_manifest_schema,selected_application_status_schema)<0)return false;
    for(auto const& feature:selected_application_features){
        if(std::printf("THERMION_SELECTED_FEATURE id=%s required=%u disposition=%s surface=%s\n",
            feature.id.data(),feature.required?1U:0U,feature_disposition_name(feature.disposition),feature.surface.data())<0)return false;
    }
    return std::fflush(stdout)==0&&!std::ferror(stdout)&&
        selected_status(root)==SelectedStatus::mock_denial_observed;
}
// Only trusted local task-context callers may submit these requests.
// No raw network work bit, thermal intent or physical input admission.
enum class SelectedLocalRequest : std::uint8_t { stop, presentation, input_loss };
template<class Post>
[[nodiscard]] bool selected_local_request(SelectedLocalRequest request,Post&& post) noexcept {
    switch(request){
    case SelectedLocalRequest::stop:return post(owner_stop_bit);
    case SelectedLocalRequest::presentation:return post(owner_display_bit);
    case SelectedLocalRequest::input_loss:return post(owner_input_loss_bit);
    }
    return false;
}
// One serialized, trusted local task-context producer. Presentation and
// status share one contiguous sequence; STOP and explicit loss are independent of stream metadata.
// No implicit rebind/retry, GPIO, ISR, network peer or thermal authority.
// A failed loss notification is an explicit unresolved delivery failure;
// caller must retire its producer and escalate, never claim STOP occurred.
enum class SelectedInputStatus : std::uint8_t {
    posted, invalid, replay, loss_posted, loss_post_failed
};
class SelectedLocalInputStream final {
    const std::uint64_t session_;
    std::uint64_t last_{};
    std::optional<SelectedInputStatus> loss_{};
    template<class Post,class Submit>
    [[nodiscard]] SelectedInputStatus sequenced(std::uint64_t session,
        std::uint64_t sequence,Post&& post,Submit&& submit) noexcept {
        using S=SelectedInputStatus;
        if(loss_)return *loss_;
        if(!session_||session!=session_||!sequence)return S::invalid;
        if(sequence<=last_)return S::replay;
        if(sequence-last_!=1)return notify_loss(post);
        if(!submit(sequence))return notify_loss(post);
        last_=sequence;
        return S::posted;
    }
public:
    explicit SelectedLocalInputStream(std::uint64_t session) noexcept:session_(session){}
    SelectedLocalInputStream(SelectedLocalInputStream const&)=delete;
    SelectedLocalInputStream& operator=(SelectedLocalInputStream const&)=delete;
    template<class Post>
    [[nodiscard]] SelectedInputStatus notify_loss(Post&& post) noexcept {
        if(loss_)return *loss_;
        // Latch before invoking the trusted, non-reentrant post adapter.
        loss_=SelectedInputStatus::loss_post_failed;
        if(selected_local_request(SelectedLocalRequest::input_loss,post))
            loss_=SelectedInputStatus::loss_posted;
        return *loss_;
    }
    template<class Post>
    [[nodiscard]] SelectedInputStatus presentation(std::uint64_t session,
        std::uint64_t sequence,Post&& post) noexcept {
        return sequenced(session,sequence,post,[&](std::uint64_t) noexcept {
            return selected_local_request(SelectedLocalRequest::presentation,post);
        });
    }
    // Same contiguous session/sequence as presentation. The bound owner
    // stages and posts the exact read identity, not a naked status bit.
    // Failure to stage/post is stream loss, never a retryable grant.
    template<class Post,class Request>
    [[nodiscard]] SelectedInputStatus status(std::uint64_t session,
        std::uint64_t sequence,Post&& post,Request&& request) noexcept {
        return sequenced(session,sequence,post,request);
    }
    template<class Post>
    [[nodiscard]] bool stop(Post&& post) noexcept {
        return selected_local_request(SelectedLocalRequest::stop,post);
    }
};
// Disabled display is exactly the empty projection; unavailable Wi-Fi
// in this projection is distinct from the unconfigured network turn.
[[nodiscard]] inline bool selected_disabled_display_ok(CandidateLocalDisplay const& d) noexcept {
    const auto& h=d.history;
    return !d.enabled&&d.wifi==WifiConnectionState::unavailable&&
        !d.printer.provider&&!d.printer.activity&&!d.printer.progress_permille&&
        h.status==thm::LocalDisplayStatus::unavailable&&!h.session&&!h.retained&&
        !h.evicted&&!h.rejected&&!h.loss_known&&!h.counters_saturated&&!h.latest&&
        !h.capture_age&&!h.snapshot_evaluated_at;
}
// Scope check for the selected profile only, not a product safety
// interlock. No unknown provider may be presented as a working one.
[[nodiscard]] inline bool selected_runtime_event_ok(NetworkOwnerEventResult const& event) noexcept {
    if(event.network.wake)return false;
    if(event.stop)return *event.stop==thm::LocalStopStatus::delivered_mock&&
        event.network.state==NetworkLoopState::invalid&&!event.display&&!event.network.turn;
    if(event.display)return event.network.state==NetworkLoopState::waiting&&!event.network.turn&&
        selected_disabled_display_ok(*event.display);
    if(event.network.state==NetworkLoopState::waiting)return !event.network.turn;
    if(event.network.state!=NetworkLoopState::serviced||!event.network.turn)return false;
    const auto& turn=*event.network.turn;
    return turn.wifi==WifiConnectionState::unconfigured&&!turn.service_running&&!turn.service_active&&
        !turn.signed_exchange&&!turn.printer_http&&!turn.cleanup_deadline
#ifdef ESP_PLATFORM
        &&!turn.periodic&&!turn.next_periodic_tick
#endif
        ;
}
// One checked publication path for startup and subsequent local events.
// Root is the serialized owner; a test witness can exercise contradictory
// observations without adding an injectable physical provider. No report
// for a non-display turn, retired/busy/non-inhibited owner, or contradictory provider.
// Caller retires the root on every non-presented result.
enum class SelectedPresentationStatus : std::uint8_t {
    presented, invalid_event, provider_scope_invalid, sink_failed
};
template<class Root,class Present>
[[nodiscard]] SelectedPresentationStatus selected_runtime_present(Root const& root,
    NetworkOwnerEventResult const& event,Present&& present) noexcept {
    using P=SelectedPresentationStatus;
    if(!event.display||!selected_runtime_event_ok(event))return P::invalid_event;
    const auto state=selected_status(root);
    if(state==SelectedStatus::owner_invalid)return P::invalid_event;
    if(state==SelectedStatus::provider_invalid)return P::provider_scope_invalid;
    const auto report=selected_status_report(state);
    return report&&present(report)?P::presented:P::sink_failed;
}
// Shared steady-state owner disposition used by the selected target and
// executable SDK qualification. A terminal event is accepted only when
// retirement has already occurred; contradictory results close the root.
// No report or automatic rearm on terminal events or refusal.
enum class SelectedOwnerDisposition : std::uint8_t { keep_running, input_lost, notification_invalid, refused, clock_failed };
template<class Root,class Present>
[[nodiscard]] SelectedOwnerDisposition selected_runtime_handle_event(Root& root,
    NetworkOwnerEventResult const& event,Present&& present) noexcept {
    using D=SelectedOwnerDisposition;
    const auto refuse=[&]() noexcept {root.close();return D::refused;};
    if(event.network.state==NetworkLoopState::input_lost||
       event.network.state==NetworkLoopState::notification_invalid||
       event.network.state==NetworkLoopState::clock_failed){
        if(event.network.turn||event.network.wake||event.stop||event.display||
           root.owner_available()||!root.inhibited())return refuse();
        if(event.network.state==NetworkLoopState::clock_failed)return D::clock_failed;
        return event.network.state==NetworkLoopState::input_lost?D::input_lost:D::notification_invalid;
    }
    if(event.display){
        if(selected_runtime_present(root,event,present)!=SelectedPresentationStatus::presented)return refuse();
    }else if(!selected_runtime_event_ok(event)||!root.owner_available()||!root.inhibited()){
        return refuse();
    }
    return D::keep_running;
}
// Trusted serialized owner-local ingress. Both presentation and status
// consume the same stream sequence. The adapter does not accept transport,
// retain a request/response, create an additional queue, or wait. A failed
// loss post retires the root without inventing a delivered loss receipt.
template<class Owner,class Post,class Present>
[[nodiscard]] SelectedStatusDelivery selected_runtime_local_status(
    SelectedRuntimeRoot& root,Owner& owner,SelectedLocalInputStream& input,
    std::uint64_t session,std::uint64_t sequence,bool local,std::string_view wire,
    SelectedStatusSink sink,Post&& post,Present&& present) noexcept {
    using D=SelectedStatusDelivery;
    using S=SelectedInputStatus;
    if(!owner.dispatch_available(root)||!root.owner_available()||!root.inhibited())return D::refused;
    owner.discard_local_read(root);
    const auto admitted=input.status(session,sequence,post,[&](std::uint64_t id) noexcept {
        return owner.request_local_read(root,id);
    });
    if(admitted==S::invalid||admitted==S::replay)return D::refused;
    if(admitted==S::loss_post_failed){root.close();return D::refused;}
    const auto event=owner.try_advance();
    if(admitted!=S::posted||event.stop||event.display||
       event.network.state!=NetworkLoopState::waiting||event.network.wake){
        owner.discard_local_read(root);
        const auto disposition=selected_runtime_handle_event(root,event,present);
        if(admitted==S::loss_posted&&disposition!=SelectedOwnerDisposition::input_lost)
            root.close();
        return D::refused;
    }
    if(!selected_runtime_event_ok(event)||!root.owner_available()||!root.inhibited()){
        owner.discard_local_read(root);root.close();return D::refused;
    }
    return root.local_status_request(owner,local,wire,sequence,sink);
}
enum class SelectedBootStatus : std::uint8_t {
    ready, stop_post_failed, stop_not_observed, display_post_failed,
    initial_turn_invalid, presentation_invalid, presentation_sink_failed, provider_scope_invalid, thermal_denial_invalid, status_delivery_failed
};
// The actual firmware and host/SDK qualification call the same bounded
// startup sequence. Post must accept local STOP/display/loss bits; Next
// must be a nonblocking notification dispatch, not an indefinite wait.
// Exactly three dispatches and one diagnostic sink call on success.
// Sink failure retires the root; no automatic restart or retry.
template<class Post,class Next,class Present>
[[nodiscard]] SelectedBootStatus selected_runtime_boot_stream(SelectedRuntimeRoot& root,
    SelectedLocalInputStream& input,Post&& post,Next&& next,Present&& present) noexcept {
    using B=SelectedBootStatus;
    auto refuse=[&](B reason) noexcept {root.close();return reason;};
    // A retired or busy root must never post startup work. Logical STOP
    // remains an inhibition observation, not proof that an owner is live.
    if(!root.owner_available())return B::stop_not_observed;
    if(!input.stop(post))return refuse(B::stop_post_failed);
    {
        const auto event=next();
        if(!event.stop||!selected_runtime_event_ok(event)||!root.owner_available()||!root.inhibited())
            return refuse(B::stop_not_observed);
    }
    // STOP was observed; now evaluate the existing sensor/safety/gate/
    // regulation/heater/fan denial chain once, without an API or timer.
    if(!root.initialize_thermal_denial())return refuse(B::thermal_denial_invalid);
    if(input.presentation(1,1,post)!=SelectedInputStatus::posted)
        return refuse(B::display_post_failed);
    {
        const auto event=next();
        if(!event.network.turn||!selected_runtime_event_ok(event)||!root.owner_available()||!root.inhibited())
            return refuse(B::initial_turn_invalid);
    }
    {
        const auto event=next();
        // A subsequent STOP can invalidate the evaluated denial without
        // making an otherwise empty display event invalid. Recheck the
        // startup-only witness at the last boundary before publication.
        if(!root.thermal_denial_observed())return refuse(B::thermal_denial_invalid);
        switch(selected_runtime_present(root,event,present)){
        case SelectedPresentationStatus::presented:break;
        case SelectedPresentationStatus::invalid_event:return refuse(B::presentation_invalid);
        case SelectedPresentationStatus::provider_scope_invalid:return refuse(B::provider_scope_invalid);
        case SelectedPresentationStatus::sink_failed:return refuse(B::presentation_sink_failed);
        }
    }
    return B::ready;
}
// The focused native/SDK fixtures may still exercise the three ordinary
// boot dispatches in isolation. Real selected startup continues directly
// into its local read using that same stream instance.
template<class Post,class Next,class Present>
[[nodiscard]] SelectedBootStatus selected_runtime_boot(SelectedRuntimeRoot& root,
    Post&& post,Next&& next,Present&& present) noexcept {
    SelectedLocalInputStream input(1);
    return selected_runtime_boot_stream(root,input,post,next,present);
}
// Concrete local diagnostic only, with no response buffer, peer, socket,
// registration or product API claim. The borrowed body cannot escape the
// synchronous read. Flush failure is a failed delivery, never admission.
[[nodiscard,gnu::noinline]] inline bool selected_runtime_publish_status(
    void*,SelectedStatusResponse const& status) noexcept {
    const auto body=status.body();
    if(status.status()!=200||status.projection()!=SelectedStatus::mock_denial_observed||
       status.content_type()!="application/json"||status.cache_control()!="no-store"||
       body.empty()||body.size()>512||status.content_length()!=body.size()||std::ferror(stdout))
        return false;
    return std::printf("THERMION_SELECTED_LOCAL_STATUS %.*s\n",static_cast<int>(body.size()),body.data())>=0&&
        std::fflush(stdout)==0&&!std::ferror(stdout);
}
// Exactly one boot-local presentation (sequence 1) followed by one local
// status request (sequence 2). No subsequent producer or implicit retry.
// The selected owner remains logically inhibited throughout all four
// nonblocking dispatches; failure retires it before metrics or idle.
template<class Owner,class Post,class Present>
[[nodiscard,gnu::noinline]] SelectedBootStatus selected_runtime_startup(
    SelectedRuntimeRoot& root,Owner& owner,SelectedLocalInputStream& input,Post&& post,Present&& present,
    SelectedStatusSink sink) noexcept {
    if(!owner.dispatch_available(root))return SelectedBootStatus::stop_not_observed;
    const auto boot=selected_runtime_boot_stream(root,input,post,[&]() noexcept {
        return owner.try_advance();
    },present);
    if(boot!=SelectedBootStatus::ready)return boot;
    constexpr std::string_view wire="GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
    const auto delivery=selected_runtime_local_status(root,owner,input,1,2,true,wire,sink,post,present);
    if(delivery!=SelectedStatusDelivery::delivered||!root.thermal_denial_observed()||
       !root.owner_available()||!root.inhibited()){
        root.close();return SelectedBootStatus::status_delivery_failed;
    }
    return SelectedBootStatus::ready;
}

// Borrowed, synchronous presentation port, like the selected read sinks.
// No callable ownership, allocation, retention or new producer capability.
// The caller keeps context alive until advance returns.
struct SelectedPresentationSink {
    void* context{};
    bool (*present)(void*,char const*) noexcept{};
    [[nodiscard]] bool operator()(char const* report) const noexcept {
        return present&&present(context,report);
    }
};

// The same serialized task owns the input session from startup through
// steady state. One pending identity, no retained envelope/sink, extra
// queue, task, timer, registration, peer or physical input producer.
template<class Owner> class SelectedRuntimeOwnerSession final {
    SelectedRuntimeRoot& root_;
    Owner& owner_;
    SelectedLocalInputStream input_{1};
    std::uint64_t pending_{};
    WebMethod pending_method_{WebMethod::invalid};
    SelectedReadRoute pending_route_{SelectedReadRoute::invalid};
    SelectedPreviewEncoding pending_encoding_{SelectedPreviewEncoding::invalid};
    bool started_{},ready_{},loss_pending_{},presentation_pending_{},stop_pending_{};
    // Keep the entire owner-local operation serialized, including
    // synchronous post and presentation callbacks outside the lower owner
    // guard. A nested call cannot post, consume, clear or close the session.
    bool engaged_{};
    struct Operation {
        bool& engaged;
        explicit Operation(bool& flag) noexcept:engaged(flag){engaged=true;}
        ~Operation(){engaged=false;}
        Operation(Operation const&)=delete;
        Operation& operator=(Operation const&)=delete;
    };
    // The facade guard alone cannot stop a captured raw SDK adapter in
    // a post/presentation callback. Borrow these wrappers only within the
    // calling operation; real SDK notification producers remain usable.
    template<class Post> [[nodiscard]] auto guard_post(Post& post) noexcept {
        return [&](std::uint32_t bits) noexcept {
            return owner_.selected_external_callback(root_,[&]() noexcept {return post(bits);});
        };
    }
    template<class Present> [[nodiscard]] auto guard_present(Present& present) noexcept {
        return [&](char const* report) noexcept {
            return owner_.selected_external_callback(root_,[&]() noexcept {return present(report);});
        };
    }
    [[nodiscard]] bool available() const noexcept {
        return owner_.dispatch_available(root_)&&!engaged_&&ready_&&root_.owner_available()&&root_.inhibited();
    }
    [[nodiscard]] bool terminal(NetworkOwnerEventResult const& event) const noexcept {
        const auto state=event.network.state;
        return state==NetworkLoopState::input_lost||state==NetworkLoopState::notification_invalid||
            state==NetworkLoopState::clock_failed;
    }
    // Session retirement also revokes the bound SDK entry, not merely
    // this facade. Leave the notification slot untouched; only a real
    // terminal event may report input loss/clock/invalid protocol.
    [[nodiscard]] bool retire_session() noexcept {
        pending_=0;pending_method_=WebMethod::invalid;pending_route_=SelectedReadRoute::invalid;
        pending_encoding_=SelectedPreviewEncoding::invalid;presentation_pending_=stop_pending_=loss_pending_=false;
        ready_=false;
        const bool revoked=owner_.revoke_selected_session(root_);
        if(root_.owner_available()||!root_.inhibited())root_.close();
        return revoked;
    }
    [[nodiscard]] SelectedOwnerDisposition refuse() noexcept {
        (void)retire_session();return SelectedOwnerDisposition::refused;
    }
    [[nodiscard]] SelectedInputStatus record_admission(SelectedInputStatus result) noexcept {
        using S=SelectedInputStatus;
        if(result==S::loss_posted)loss_pending_=true;
        if(result==S::loss_post_failed)(void)refuse();
        return result;
    }
public:
    SelectedRuntimeOwnerSession(SelectedRuntimeRoot& root,Owner& owner) noexcept:root_(root),owner_(owner){}
    SelectedRuntimeOwnerSession(SelectedRuntimeOwnerSession const&)=delete;
    SelectedRuntimeOwnerSession& operator=(SelectedRuntimeOwnerSession const&)=delete;
    template<class Post,class Present>
    [[nodiscard]] SelectedBootStatus startup(Post&& post,Present&& present,SelectedStatusSink sink) noexcept {
        if(!owner_.dispatch_available(root_)||engaged_||started_)return SelectedBootStatus::stop_not_observed;
        Operation operation(engaged_);
        started_=true;
        const auto result=selected_runtime_startup(root_,owner_,input_,guard_post(post),guard_present(present),sink);
        ready_=result==SelectedBootStatus::ready;
        if(!ready_)(void)retire_session();
        return result;
    }
    // Only the bound owner task can submit a contiguous, typed GET/HEAD
    // read. Reject unsupported methods before staging/posting; retain only
    // the accepted identity and method, never a borrowed wire or sink.
    // Foreign/replay refusals do not discard a lower grant: staging the
    // accepted identity performs the existing grant replacement itself.
    template<class Post>
    [[nodiscard,gnu::noinline]] SelectedInputStatus request_status(
        std::uint64_t session,std::uint64_t sequence,WebMethod method,Post&& post) noexcept {
        using S=SelectedInputStatus;
        if(!available()||pending_||presentation_pending_||stop_pending_||loss_pending_||
           (method!=WebMethod::get&&method!=WebMethod::head))return S::invalid;
        Operation operation(engaged_);
        const auto result=input_.status(session,sequence,guard_post(post),[&](std::uint64_t id) noexcept {
            return owner_.request_local_read(root_,id);
        });
        if(result==S::posted){pending_=sequence;pending_method_=method;pending_route_=SelectedReadRoute::status;}
        return record_admission(result);
    }
    // Same single slot and sequence as status and presentation. No request
    // string, body, response plan, sink or second notification lane retained.
    template<class Post>
    [[nodiscard]] SelectedInputStatus request_preview(std::uint64_t session,std::uint64_t sequence,
        WebMethod method,SelectedPreviewEncoding encoding,Post&& post) noexcept {
        using S=SelectedInputStatus;
        if(!available()||pending_||presentation_pending_||stop_pending_||loss_pending_||
           (method!=WebMethod::get&&method!=WebMethod::head)||!selected_preview_encoding_valid(encoding))return S::invalid;
        Operation operation(engaged_);
        const auto result=input_.status(session,sequence,guard_post(post),[&](std::uint64_t id) noexcept {
            return owner_.request_local_read(root_,id);
        });
        if(result==S::posted){pending_=sequence;pending_method_=method;pending_route_=SelectedReadRoute::preview;pending_encoding_=encoding;}
        return record_admission(result);
    }
    // Presentation uses the very same contiguous sequence and one pending
    // observation lane. Contention is a refusal, not a consumed sequence.
    template<class Post>
    [[nodiscard]] SelectedInputStatus request_presentation(
        std::uint64_t session,std::uint64_t sequence,Post&& post) noexcept {
        using S=SelectedInputStatus;
        if(!available()||pending_||presentation_pending_||stop_pending_||loss_pending_)return S::invalid;
        Operation operation(engaged_);
        // A foreign/replayed presentation never reaches its submit callback
        // and cannot discard an unrelated lower read. An admitted display
        // still supersedes the grant before posting the real notification.
        const auto result=input_.presentation(session,sequence,[&](std::uint32_t bits) noexcept {
            if(bits==owner_display_bit)owner_.discard_local_read(root_);
            return guard_post(post)(bits);
        });
        if(result==S::posted)presentation_pending_=true;
        return record_admission(result);
    }
    // STOP and explicit loss do not require sequence metadata and may
    // supersede a pending presentation/read. Failed STOP posting becomes
    // explicit input loss, not a delivered STOP or an implicit retry.
    template<class Post>
    [[nodiscard]] SelectedInputStatus request_stop(Post&& post) noexcept {
        using S=SelectedInputStatus;
        if(!available()||stop_pending_||loss_pending_)return S::invalid;
        Operation operation(engaged_);
        if(input_.stop(guard_post(post))){stop_pending_=true;return S::posted;}
        return record_admission(input_.notify_loss(guard_post(post)));
    }
    template<class Post>
    [[nodiscard]] SelectedInputStatus request_loss(Post&& post) noexcept {
        if(!available())return SelectedInputStatus::invalid;
        Operation operation(engaged_);
        return record_admission(input_.notify_loss(guard_post(post)));
    }
    // Explicit owner-local abort of a partially delivered startup handoff.
    // Do not take pending bits or synthesize STOP/loss. A foreign or nested
    // caller cannot retire the session, and an already retired one is inert.
    [[nodiscard]] bool abort_handoff() noexcept {
        if(!available())return false;
        Operation operation(engaged_);
        return retire_session();
    }
    // Consume the staged identity in the same notification turn or
    // discard it on priority/terminal events. The bounded local path
    // never blocks waiting for its own missing notification.
    // Only this non-template overload contains the full dispatch. The
    // adapter below borrows the original callable (including const or
    // mutable lvalues and temporaries) for this invocation, never a copy.
    [[nodiscard,gnu::noinline]] SelectedOwnerDisposition advance(SelectedPresentationSink present,SelectedStatusSink sink,SelectedPreviewSink preview={}) noexcept {
        using D=SelectedOwnerDisposition;
        if(!available())return D::refused;
        Operation operation(engaged_);
        const auto id=pending_;
        const auto method=pending_method_;
        const auto route=pending_route_;
        const auto encoding=pending_encoding_;
        const bool loss=loss_pending_,presentation=presentation_pending_,stop=stop_pending_;
        pending_=0;pending_method_=WebMethod::invalid;pending_route_=SelectedReadRoute::invalid;
        pending_encoding_=SelectedPreviewEncoding::invalid;presentation_pending_=stop_pending_=loss_pending_=false;
        const auto event=(id||loss||presentation||stop)?owner_.try_advance():owner_.advance();
        // A lost priority notification, a missing presentation, or an
        // unbound display bit cannot authorize a publication. Genuine
        // STOP and terminal events still take precedence over both lanes.
        if(!terminal(event)&&((loss)||(stop&&!event.stop)||
           (!event.stop&&(presentation!=bool(event.display)))))return refuse();
        if(id&&!event.stop&&!event.display&&event.network.state==NetworkLoopState::waiting&&
           !event.network.wake&&selected_runtime_event_ok(event)&&root_.owner_available()&&root_.inhibited()){
            if(method==WebMethod::get||method==WebMethod::head){
                if(route==SelectedReadRoute::status&&encoding==SelectedPreviewEncoding::invalid&&
                   root_.local_status_api(owner_,true,method,id,sink)==SelectedStatusDelivery::delivered)
                    return D::keep_running;
                if(route==SelectedReadRoute::preview&&selected_preview_encoding_valid(encoding)&&
                   root_.local_preview_metadata(owner_,method,encoding,id,preview)==SelectedStatusDelivery::delivered)
                    return D::keep_running;
            }
            return refuse();
        }
        // No staged identity means no publication, even if a naked or
        // unrelated notification produced a grant. STOP/loss/invalid bits
        // reuse the actual owner priority semantics, never the sink.
        owner_.discard_local_read(root_);
        const auto disposition=selected_runtime_handle_event(root_,event,guard_present(present));
        if(loss&&disposition!=D::input_lost)return refuse();
        if(disposition!=D::keep_running&&!retire_session())return D::refused;
        return disposition;
    }
    template<class Present> requires (
        !std::is_same_v<std::remove_cvref_t<Present>,SelectedPresentationSink>&&
        std::is_nothrow_invocable_r_v<bool,Present&,char const*>)
    [[nodiscard,gnu::always_inline]] SelectedOwnerDisposition advance(Present&& present,
        SelectedStatusSink sink,SelectedPreviewSink preview={}) noexcept {
        // A short-lived adapter also handles function lvalues without
        // converting function pointers to object pointers or casting away
        // constness. Only the single checked dispatch can call this port.
        auto borrow=[&present](char const* report) noexcept {return present(report);};
        const SelectedPresentationSink port{std::addressof(borrow),[](void* context,char const* report) noexcept {
            return (*static_cast<decltype(borrow)*>(context))(report);
        }};
        return advance(port,sink,preview);
    }
};
// The separate marker distinguishes the one steady-state handoff
// diagnostic from startup. Valid stale/unavailable projections are
// truthful diagnostics, not evidence of enabled hardware or transport.
[[nodiscard,gnu::noinline]] inline bool selected_runtime_publish_steady_status(
    void*,SelectedStatusResponse const& status) noexcept {
    const auto body=status.body();
    if(status.status()!=200||!selected_status_report(status.projection())||
       status.content_type()!="application/json"||status.cache_control()!="no-store"||
       body.empty()||body.size()>512||status.content_length()!=body.size()||std::ferror(stdout))
        return false;
    return std::printf("THERMION_SELECTED_STEADY_STATUS %.*s\n",static_cast<int>(body.size()),body.data())>=0&&
        std::fflush(stdout)==0&&!std::ferror(stdout);
}

// One bounded boot-to-steady handoff shared by target and real SDK Linux.
// keep_running alone is not a delivery receipt: genuine priority STOP can
// cancel a read/presentation. Require exactly one synchronous sink call
// per scheduled turn; a partial handoff retires the bound adapter.
template<class Owner,class Post,class Present>
[[nodiscard,gnu::noinline]] bool selected_runtime_handoff(SelectedRuntimeOwnerSession<Owner>& session,
    Post&& post,Present&& present,SelectedStatusSink status,SelectedPreviewSink preview) noexcept {
    using S=SelectedInputStatus;using D=SelectedOwnerDisposition;
    const auto refuse=[&]() noexcept {(void)session.abort_handoff();return false;};
    bool published=false;
    const auto once=[&](char const* report) noexcept {
        if(published||!present(report))return false;
        published=true;return true;
    };
    if(session.request_presentation(1,3,post)!=S::posted||
       session.advance(once,status)!=D::keep_running||!published)return refuse();
    struct StatusContext {SelectedStatusSink sink;bool delivered{};} sc{status};
    const SelectedStatusSink status_once{&sc,[](void* opaque,SelectedStatusResponse const& r) noexcept {
        auto& c=*static_cast<StatusContext*>(opaque);
        if(c.delivered||r.projection()!=SelectedStatus::mock_denial_observed||!c.sink(r))return false;
        c.delivered=true;return true;
    }};
    if(session.request_status(1,4,WebMethod::get,post)!=S::posted||
       session.advance(present,status_once)!=D::keep_running||!sc.delivered)return refuse();
    struct PreviewContext {SelectedPreviewSink sink;bool delivered{};} pc{preview};
    const SelectedPreviewSink preview_once{&pc,[](void* opaque,SelectedPreviewMetadata const& r) noexcept {
        auto& c=*static_cast<PreviewContext*>(opaque);
        if(c.delivered||r.projection()!=SelectedStatus::mock_denial_observed||r.status()!=200||
           r.method()!=WebMethod::head||!c.sink(r))return false;
        c.delivered=true;return true;
    }};
    if(session.request_preview(1,5,WebMethod::head,SelectedPreviewEncoding::gzip,post)!=S::posted||
       session.advance(present,status,preview_once)!=D::keep_running||!pc.delivered)return refuse();
    return true;
}
// HEAD metadata only. No body, listener or external transfer is admitted.
[[nodiscard,gnu::noinline]] inline bool selected_runtime_publish_steady_preview(
    void*,SelectedPreviewMetadata const& r) noexcept {
    if(r.status()!=200||r.method()!=WebMethod::head||r.projection()!=SelectedStatus::mock_denial_observed||
       !r.content_length()||r.content_encoding()!="gzip"||r.content_type().empty()||
       r.cache_control()!="no-store"||r.vary()!="Accept-Encoding"||std::ferror(stdout))return false;
    return std::printf("THERMION_SELECTED_STEADY_PREVIEW scope=metadata_only method=HEAD status=200 transport=unavailable gzip_bytes=%zu\n",
        r.content_length())>=0&&std::fflush(stdout)==0&&!std::ferror(stdout);
}

}
#endif
