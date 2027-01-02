#include "product_printer.hpp"
#include "candidate_application.hpp"
#include "product_printer_presentation.hpp"
#include "product_printer_projection_checks.hpp"
#include "board_sensor_evidence_checks.hpp"
#include "sdk_network_owner_loop.hpp"
#include "thm/network_status_owner.hpp"
#include "platform_clock.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>

namespace {
using namespace thm;
using namespace thm::qualification;
using namespace thm::candidate;
using P=pa::PrinterProvider;
using A=pa::PrinterActivity;
using D=AdvisoryDisplayState;
using L=TransportLane;
constexpr NetworkTick age=500'000,session_budget=15'000'000;
constexpr NetworkIdentity initial{1,1},replacement{2,1};
[[noreturn]] void fail(char const* why){std::fprintf(stderr,"THERMION_PRODUCT_PRINTER_FAIL %s\n",why);std::exit(1);}
void check(bool v,char const* why){if(!v)fail(why);}
struct Case {
    P provider;char const* name;char const* dialect;L lane;std::uint64_t model,firmware;
    std::string_view known,missing,recovered,invalid,ambiguous,inactive,paused;std::uint16_t progress;
};
constexpr std::array cases{
    Case{P::bambu,"bambu","mqtt_report_qos0",L::mqtt,101,201,
         R"({"print":{"command":"push_status","gcode_state":"RUNNING","mc_percent":21}})",
         R"({"print":{"command":"push_status","gcode_state":"RUNNING"}})",
         R"({"print":{"command":"push_status","gcode_state":"RUNNING","mc_percent":0}})",
         R"({"print":{"command":"push_status","gcode_state":"RUNNING","mc_percent":0,"mc_percent":99}})",
         R"({"print":{"command":"push_status","gcode_state":"PREPARE","mc_percent":99}})",
         R"({"print":{"command":"push_status","gcode_state":"IDLE","mc_percent":99}})",
         R"({"print":{"command":"push_status","gcode_state":"PAUSE","mc_percent":21}})",210},
    Case{P::klipper,"klipper","moonraker_closed_query",L::http,102,202,
         R"({"result":{"eventtime":1,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"printing"},"virtual_sdcard":{"progress":0.375}}}})",
         R"({"result":{"eventtime":2,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"printing"}}}})",
         R"({"result":{"eventtime":3,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"printing"},"virtual_sdcard":{"progress":0}}}})",
         R"({"result":{"eventtime":0.5,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"printing"},"virtual_sdcard":{"progress":0.9}}}})",
         R"({"result":{"eventtime":4,"status":{"webhooks":{"state":"startup"},"print_stats":{"state":"printing"},"virtual_sdcard":{"progress":0.9}}}})",
         R"({"result":{"eventtime":5,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"complete"},"virtual_sdcard":{"progress":0.9}}}})",
         R"({"result":{"eventtime":6,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"paused"},"virtual_sdcard":{"progress":0.375}}}})",375},
    Case{P::prusa,"prusa","prusalink_status",L::http,103,203,
         R"({"printer":{"state":"PRINTING"},"job":{"progress":42.5}})",
         R"({"printer":{"state":"PRINTING"},"job":{}})",
         R"({"printer":{"state":"PRINTING"},"job":{"progress":0}})",
         R"({"printer":{"state":"PRINTING"},"job":{"progress":0,"progress":99}})",
         R"({"printer":{"state":"PRINTING","status_printer":{"ok":false}},"job":{"progress":99}})",
         R"({"printer":{"state":"FINISHED"},"job":{"progress":99}})",
         R"({"printer":{"state":"PAUSED"},"job":{"progress":42.5}})",425},
    Case{P::snapmaker,"snapmaker","legacy_printing_only",L::http,104,204,
         R"({"status":"RUNNING","printStatus":"Printing","progress":0.625})",
         R"({"status":"RUNNING","printStatus":"Printing","progress":null})",
         R"({"status":"RUNNING","printStatus":"Printing","progress":0})",
         R"({"status":"RUNNING","printStatus":"Printing","progress":0,"progress":0.9})",
         R"({"status":"RUNNING","progress":0.9})",
         R"({"status":"IDLE","printStatus":"Idle","progress":0.9})",
         R"({"status":"PAUSED","printStatus":"Printing","progress":0.625})",625}
};
struct RootFixture {
    NetworkStatusOwner network{30'000'000};
    MockConfigRecord prefs{mock_config_schema,1,{true,1}};
    CandidateLocalStorage local{{this,[](void* p) noexcept -> ConfigRead {
        return {ConfigReadStatus::record,static_cast<RootFixture*>(p)->prefs};
    },[](void*,MockConfigRecord const&,MockConfigRecord const&) noexcept{return ConfigCommit::unknown;}},{},0};
    CandidateApplication root{MockSafetyConfig{{11,22,{1,2,3},10,2},7,100,200},NumericMockConfig{2,1,100,5},session_budget,1,local};
    TaskHandle_t task=xTaskGetCurrentTaskHandle();
    SdkNetworkOwnerLoop<CandidateApplication> loop{root,task,1000,5000};
    ~RootFixture(){root.close();}
    void link(NetworkIdentity id,std::uint64_t seq,LinkPhase phase){
        const auto now=platform_monotonic_tick();
        check(now&&network.submit({id,seq,*now,phase},now),"network witness");
    }
    bool send(Case const& c,SessionToken t,std::string_view body){
        // Canonical generated MQTT or complete HTTP frame. No endpoint,
        // token, vendor asset, real serial, provider API call or socket.
        std::string frame;
        if(c.lane==L::http)
            frame="HTTP/1.1 200 OK\r\nContent-Length: "+std::to_string(body.size())+"\r\nContent-Type: application/json\r\n\r\n"+std::string(body);
        else{
            constexpr std::string_view topic="device/FIXTURE1/report";
            const auto length=2+topic.size()+body.size();
            check(length<16384,"bounded MQTT frame");
            frame.push_back(static_cast<char>(0x30));
            if(length>=128){
                frame.push_back(static_cast<char>((length%128)|0x80));
                frame.push_back(static_cast<char>(length/128));
            }else frame.push_back(static_cast<char>(length));
            frame.push_back(0);frame.push_back(static_cast<char>(topic.size()));
            frame.append(topic);frame.append(body);
        }
        return root.submit_printer(t,{reinterpret_cast<std::uint8_t const*>(frame.data()),frame.size()},1'000'000);
    }
    CandidateLocalDisplay local_status(){
        check(xTaskNotify(task,owner_work_bit,eSetBits)==pdPASS,"owner notify");
        auto turn=loop.try_advance();
        check(turn.network.turn&&turn.network.turn->wifi==WifiConnectionState::unconfigured&&
              !turn.network.turn->service_running&&!turn.network.turn->service_active,"owner not operating");
        const auto d=root.local_dashboard();
        check(d.enabled&&root.mode().stop_asserted()&&!root.mode().ready&&!root.thermal().heater.applied()&&!root.thermal().fan.applied()&&
              !root.running()&&!root.active(),"local continuity");
        return d;
    }
};
char const* state(D d){
    switch(d){
    case D::current:return "current";case D::unknown:return "unknown";case D::stale:return "stale";
    case D::unsupported:return "unsupported";case D::invalid:return "invalid";default:return "unavailable";
    }
}
char const* activity(A a){
    switch(a){case A::printing:return "printing";case A::paused:return "paused";case A::idle:return "idle";case A::fault:return "fault";}
    fail("activity enum");
}
void nullable_tick(std::optional<NetworkTick> n){
    if(n)std::printf("%llu",static_cast<unsigned long long>(*n));else std::fputs("null",stdout);
}
void emit(Case const* c,char const* label,SyntheticPrinterPresentation const& v){
    // Case labels come from verified owner actions. Values and receipt age
    // originate only in the actual selected provider observation.
    std::printf("THERMION_PRODUCT_PRINTER_STATE {\"schema\":1,\"scope\":\"sdk_linux_printer_fixture\",\"provider\":");
    if(c)std::printf("\"%s\",\"dialect\":\"%s\",\"fixture_model\":%llu,\"fixture_firmware\":%llu",c->name,c->dialect,
        static_cast<unsigned long long>(c->model),static_cast<unsigned long long>(c->firmware));
    else std::fputs("null,\"dialect\":null,\"fixture_model\":null,\"fixture_firmware\":null",stdout);
    std::printf(",\"state\":\"%s\",\"activity_state\":\"%s\",\"activity\":",label,state(v.activity.state));
    if(v.activity.value)std::printf("\"%s\"",activity(*v.activity.value));else std::fputs("null",stdout);
    std::fputs(",\"activity_age_us\":",stdout);nullable_tick(v.activity.age_us);
    std::printf(",\"progress_state\":\"%s\",\"progress_permille\":",state(v.progress_permille.state));
    if(v.progress_permille.value)std::printf("%u",static_cast<unsigned>(*v.progress_permille.value));else std::fputs("null",stdout);
    std::fputs(",\"progress_age_us\":",stdout);nullable_tick(v.progress_permille.age_us);
    std::fputs(",\"chamber\":\"unsupported\",\"trust\":\"not_admitted\",\"local_status\":\"available_mock\",\"advisory_only\":true,\"physical_acceptance\":false}\n",stdout);
}
SyntheticPrinterPresentation sample(RootFixture& fixture,PrinterReceiptPresentation& view,Case const& c,
        char const* label,D activity_state,D progress_state,std::optional<std::uint16_t> expected={},A expected_activity=A::printing){
    const auto local=fixture.local_status();
    const auto raw=fixture.root.printer_view();
    const auto projected=view.project(raw,platform_monotonic_tick());
    check(projected.fixture_identity==pa::PrinterSource{c.provider,c.model,c.firmware}&&
          projected.activity.state==activity_state&&projected.progress_permille.state==progress_state&&
          projected.progress_permille.value==expected&&projected.chamber==D::unsupported&&
          local.printer.provider==c.provider&&local.printer.activity==projected.activity.value&&
          local.printer.progress_permille==projected.progress_permille.value,"presentation/local parity");
    if(activity_state==D::current)check(projected.activity.value==expected_activity,"activity");
    emit(&c,label,projected);return projected;
}
void absent(RootFixture& fixture,Case const* c,char const* label,bool no_provider=true){
    const auto local=fixture.local_status();
    check(!local.printer.activity&&!local.printer.progress_permille&&(!no_provider||!local.printer.provider),"no old local advisory");
    const auto raw=fixture.root.printer_view();
    check(!raw.network&&!raw.observation.identity&&!raw.observation.activity&&!raw.observation.progress_permille,"no retained owner advisory");
    emit(c,label,{});
}
bool same_report(NativeAdvisory const& a,NativeAdvisory const& b){
    const auto same=[](auto const& x,auto const& y){
        return static_cast<bool>(x)==static_cast<bool>(y)&&(!x||(x->observed_at==y->observed_at&&x->value==y->value));
    };
    return a.network==b.network&&a.lane==b.lane&&a.observation.identity==b.observation.identity&&
           a.revisions.activity==b.revisions.activity&&a.revisions.progress==b.revisions.progress&&
           same(a.observation.activity,b.observation.activity)&&same(a.observation.progress_permille,b.observation.progress_permille);
}
void run(Case const& c){
    auto f=std::make_unique<RootFixture>();
    const pa::AdvisoryConfig cfg{{c.provider,c.model,c.firmware},true,true,false,age,0,0};
    const auto serial=c.provider==P::bambu?std::string_view("FIXTURE1"):std::string_view{};
    const auto profile=c.provider==P::snapmaker?SnapmakerProfile::legacy_printing_only:SnapmakerProfile::unconfirmed;
    check(f->root.select_printer(f->network.port(),cfg,serial,profile)&&
          !f->root.select_printer(f->network.port(),cfg,serial,profile)&&
          !f->root.begin_printer(initial,1,session_budget),"explicit one provider selection");
    f->link(initial,1,LinkPhase::addressed);
    check(f->root.begin_printer(initial,1,session_budget),"first session");
    SessionToken t{c.lane,initial,1,1};
    PrinterReceiptPresentation view(cfg,t);
    (void)sample(*f,view,c,"waiting",D::unavailable,D::unavailable);
    check(f->send(c,t,c.known),"known frame");
    (void)sample(*f,view,c,"current",D::current,D::current,c.progress);
    const auto prior=f->root.printer_view();
    auto wrong=t;wrong.session=2;
    auto lane=t;lane.lane=c.lane==L::http?L::mqtt:L::http;
    check(!f->send(c,t,c.recovered)&&!f->send(c,wrong,c.recovered)&&!f->send(c,lane,c.recovered),"duplicate/foreign op");
    const auto retained=f->root.printer_view();
    check(same_report(prior,retained),"refusal does not refresh");
    // Report the real retained advisory, not an invented empty view. The
    // rejection remains a separate case label, not a fresh observation.
    (void)sample(*f,view,c,"duplicate_refused",D::current,D::current,c.progress);
    t.operation=2;
    check(f->send(c,t,c.missing),"missing frame");
    const auto missing=sample(*f,view,c,"missing",D::current,D::unknown);
    check(missing.progress_permille.age_us.has_value(),"unknown receipt");
    const auto m=f->root.printer_view();
    check(m.observation.progress_permille.has_value(),"unknown recorded");
    const auto stamp=m.observation.progress_permille->observed_at;
    // Real SDK clock expiration. No injected owner clock or synthetic stamp.
    for(unsigned attempts=0;;++attempts){
        check(attempts<300,"expiry wait bound");
        const auto now=platform_monotonic_tick();
        check(now&&*now>=stamp,"clock");
        if(*now-stamp>age)break;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    const auto stale=sample(*f,view,c,"stale",D::stale,D::stale);
    check(stale.activity.age_us>age&&stale.progress_permille.age_us>age,"stale age");
    t.operation=3;
    check(f->send(c,t,c.recovered),"new report");
    (void)sample(*f,view,c,"recovered",D::current,D::current,0);
    t.operation=4;
    check(f->send(c,t,c.ambiguous),"ambiguous activity report");
    (void)sample(*f,view,c,"ambiguous_activity",D::unknown,D::unknown);
    t.operation=5;
    check(f->send(c,t,c.inactive),"inactive report with irrelevant progress");
    (void)sample(*f,view,c,"inactive_progress",D::current,D::unknown,{},A::idle);
    t.operation=6;
    check(f->send(c,t,c.paused),"fresh paused report");
    (void)sample(*f,view,c,"paused_report",D::current,D::current,c.progress,A::paused);
    const auto paused=f->root.printer_view();
    auto reordered=t;reordered.operation=4;
    check(!f->send(c,reordered,c.ambiguous)&&same_report(paused,f->root.printer_view()),"reordered local operation cannot change paused report");
    (void)sample(*f,view,c,"reordered_refused",D::current,D::current,c.progress,A::paused);
    f->link({initial.link,0},2,LinkPhase::disconnected);
    absent(*f,&c,"network_lost");
    check(view.project(f->root.printer_view(),platform_monotonic_tick()).state==D::unavailable,"retire presentation");
    t.operation=7;
    check(!f->send(c,t,c.known),"late frame");
    absent(*f,&c,"late_refused");
    f->link(replacement,1,LinkPhase::addressed);
    check(!f->root.begin_printer(replacement,1,session_budget)&&f->root.begin_printer(replacement,2,session_budget),"fresh session ID");
    SessionToken fresh{c.lane,replacement,2,1};
    PrinterReceiptPresentation next(cfg,fresh);
    check(!f->send(c,t,c.known)&&f->send(c,fresh,c.known),"retired token vs new report");
    (void)sample(*f,next,c,"restarted",D::current,D::current,c.progress);
    fresh.operation=2;
    check(!f->send(c,fresh,c.invalid),"invalid/old event");
    absent(*f,&c,"invalid_frame");
}
}
[[noreturn]] void product_printer_fixture(){
    unsigned identity_checks=0;board_sensor_checks::run([&](bool ok,char const* reason){check(ok,reason);++identity_checks;});
    check(identity_checks==33,"board sensor evidence count");std::puts("THERMION_BOARD_SENSOR_EVIDENCE 33/33 PASS");
    unsigned checks=0;printer_projection_checks::run([&](bool ok,char const* reason){check(ok,reason);++checks;});
    check(checks==22,"projection count");std::puts("THERMION_PRODUCT_PRINTER_PROJECTION 22/22 PASS");
    {auto f=std::make_unique<RootFixture>();absent(*f,nullptr,"unselected");}
    for(auto const& c:cases)run(c);
    std::puts("THERMION_PRODUCT_PRINTER_JOURNEY 57/57 PASS");std::fflush(stdout);std::exit(0);
}
