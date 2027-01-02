#include "product_wifi.hpp"
#include "candidate_application.hpp"
#include "sdk_network_owner_loop.hpp"
#include "station_network_events.hpp"
#include "station_trial_driver.hpp"
#include "platform_clock.hpp"
#include "nvs_flash.h"
#include "esp_private/partition_linux.h"
#include <sodium.h>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace {
using namespace thm;
using namespace thm::candidate;
using namespace thm::qualification;
using R=WifiSetupResult;
using S=WifiConnectionState;
constexpr NetworkTick duration=30'000'000;
[[noreturn]] void fail(char const* why){std::fprintf(stderr,"THERMION_PRODUCT_WIFI_FAIL %s\n",why);std::exit(1);}
void check(bool ok,char const* why){if(!ok)fail(why);}
void seed(){
    auto* m=esp_partition_get_file_mmap_ctrl_input();
    constexpr char table[]="partition-table.bin";
    check(m&&m->flash_file_name[0]=='\0'&&m->partition_file_name[0]=='\0'&&
          m->flash_file_size==0&&sizeof(table)<=sizeof(m->partition_file_name),"mapping");
    std::memcpy(m->partition_file_name,table,sizeof table);m->remove_dump=true;
    check(nvs_flash_init_partition("thm_local")==ESP_OK,"init");
}
void bootstrap(){
    // Explicit fixture preparation, not product provisioning. A fresh
    // missing record must not be silently initialized by the owner.
    nvs_handle_t h{};
    check(nvs_open_from_partition("thm_local","wifi_profile",NVS_READWRITE,&h)==ESP_OK&&h,"seed open");
    constexpr std::array<std::uint8_t,20> record{'T','H','W','1',0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,10};
    check(nvs_set_blob(h,"selected",record.data(),record.size())==ESP_OK&&nvs_commit(h)==ESP_OK,"seed");
    nvs_close(h);
}
void reopen(){check(nvs_flash_deinit_partition("thm_local")==ESP_OK&&nvs_flash_init_partition("thm_local")==ESP_OK,"reopen");}
enum class Fault {none,before,after,loss_after_success};
struct Fixture {
    // Explicit single producer in this synchronous isolated process.
    // Its fence is a test fact, never evidence of real SDK RF quiescence.
    TaskHandle_t task=xTaskGetCurrentTaskHandle();
    StationEventQueue events{duration,station_task_wake(task)};
    StationCredentialSlot slot;
    bool producer{},approved=true;
    unsigned starts{},stops{},commits{};
    Fault fault;
    StationTrialDriver driver{slot.port(),
        {this,[](void* p,StationCredentials const&,NetworkTick,NetworkTick) noexcept {
            auto& f=*static_cast<Fixture*>(p);++f.starts;
            if(f.producer)return false;
            f.producer=true;return true;
        },[](void* p) noexcept {
            auto& f=*static_cast<Fixture*>(p);++f.stops;f.producer=false;
            (void)f.events.enqueue(StationEvent::stream_lost,{});return true;
        }},
        {this,[](void* p,WifiSetupRequest const&) noexcept {
            auto& f=*static_cast<Fixture*>(p);return !f.producer&&f.events.first_start().has_value();
        },[](void* p) noexcept {return static_cast<Fixture*>(p)->events.trial_evidence();},
        [](void* p,WifiSetupRequest const&) noexcept {
            auto& f=*static_cast<Fixture*>(p);(void)f.events.enqueue(StationEvent::stream_lost,{});
            return !f.producer;
        },[](void* p,WifiSetupRequest const& r,std::span<std::uint8_t const> ssid,NetworkTick n) noexcept {
            return static_cast<Fixture*>(p)->events.arm_trial(r,ssid,n);
        }}};
    NvsWifiProfileBackend storage{driver.port()};
    WifiSetupBackend backend=storage.backend();
    MockConfigRecord prefs{mock_config_schema,1,{true,1}};
    CandidateLocalStorage local{{this,[](void* p) noexcept -> ConfigRead {
        return {ConfigReadStatus::record,static_cast<Fixture*>(p)->prefs};
    },[](void*,MockConfigRecord const&,MockConfigRecord const&) noexcept{return ConfigCommit::unknown;}},{},0};
    CandidateWifiSetup wifi{
        {this,[](void* p) noexcept {auto& f=*static_cast<Fixture*>(p);return f.backend.read(f.backend.context);},
         [](void* p,WifiSetupRequest const& r) noexcept {auto& f=*static_cast<Fixture*>(p);return f.backend.stage(f.backend.context,r);},
         [](void* p) noexcept {auto& f=*static_cast<Fixture*>(p);return f.backend.trial(f.backend.context);},
         [](void* p,WifiSetupRequest const& r,WifiProfileRecord a,WifiProfileRecord b) noexcept {
             auto& f=*static_cast<Fixture*>(p);++f.commits;if(f.fault==Fault::before)return false;
             const bool ok=f.backend.commit(f.backend.context,r,a,b);
             if(ok&&f.fault==Fault::loss_after_success)f.lose();
             return ok&&f.fault!=Fault::after;
         },[](void* p,WifiSetupRequest const& r) noexcept {auto& f=*static_cast<Fixture*>(p);return f.backend.abort(f.backend.context,r);}},
        {this,[](void* p,WifiSetupAction,WifiSetupRequest const&,NetworkTick) noexcept {return static_cast<Fixture*>(p)->approved;}},
        events.port(),duration,duration,&slot,{},{},
        {&events,[](void* p) noexcept {return static_cast<StationEventQueue*>(p)->retired();}}};
    CandidateApplication root{MockSafetyConfig{{11,22,{1,2,3},10,2},7,100,200},NumericMockConfig{2,1,100,5},duration,1,local,{},wifi};
    SdkNetworkOwnerLoop<CandidateApplication> loop{root,task,1000,5000};
    explicit Fixture(Fault injection=Fault::none,bool existing=true):fault(injection){
        check(storage.open_existing(true)==existing,"open selection");
        check(events.enqueue(StationEvent::started,platform_monotonic_tick()),"started");
        (void)raw();
        check(events.first_start().has_value(),"consume start");
    }
    ~Fixture(){root.close();storage.close();}
    std::optional<NetworkStatus> raw(){return events.port().current(platform_monotonic_tick());}
    R begin(std::uint64_t seq,std::uint64_t gen,std::uint64_t profile,bool restore=false,bool valid=true){
        std::array<std::uint8_t,3> id{65,66,67};
        std::array<std::uint8_t,8> pass{49,50,51,52,53,54,55,56};
        const auto bytes=valid?std::span<std::uint8_t const>(pass):std::span<std::uint8_t const>{};
        const auto r=restore?root.begin_local_wifi_restore(seq,gen,profile,duration,id,bytes,true):
            root.begin_local_wifi_setup(seq,gen,profile,duration,id,bytes,true);
        sodium_memzero(id.data(),id.size());sodium_memzero(pass.data(),pass.size());return r;
    }
    void associate(){
        std::array<std::uint8_t,3> id{65,66,67};
        const bool ok=events.enqueue_association(id,platform_monotonic_tick());sodium_memzero(id.data(),id.size());
        check(producer&&ok,"association fixture");
    }
    void address(){check(producer&&events.enqueue(StationEvent::ipv4_ready,platform_monotonic_tick()),"IP fixture");}
    void lose(){producer=false;check(!events.enqueue(StationEvent::ipv4_lost,platform_monotonic_tick()),"loss retires trial");}
    void snapshot(char const* state,S expected,std::optional<LinkPhase> phase,
                  std::optional<WifiProfileRecord> durable,char const* setup){
        const auto observed=raw();
        check((observed?std::optional{observed->phase}:std::nullopt)==phase,"raw association/IP");
        check(xTaskNotify(task,owner_work_bit,eSetBits)==pdPASS,"notify");
        const auto t=loop.try_advance();
        check(t.network.turn&&t.network.turn->wifi==expected&&!t.network.turn->service_active&&
              !t.network.turn->service_running,"owner state");
        const auto display=root.local_dashboard();
        check(display.enabled&&display.wifi==expected&&root.mode().stop_asserted()&&
              !root.running()&&!root.active(),"local status/stop");
        check(NvsWifiProfileBackend::read_existing()==durable,"durable selection");
        const char* link=!phase?"unavailable":*phase==LinkPhase::disconnected?"disconnected":
            *phase==LinkPhase::associated?"associated":"addressed";
        const char* ip=phase&&*phase==LinkPhase::addressed?"observed":phase?"not_observed":"unavailable";
        std::printf("THERMION_PRODUCT_WIFI_STATE {\"schema\":1,\"scope\":\"sdk_linux_wifi_fixture\",\"state\":\"%s\",\"setup\":\"%s\",\"link\":\"%s\",\"ip\":\"%s\",\"profile_generation\":",state,setup,link,ip);
        if(durable)std::printf("%llu",static_cast<unsigned long long>(durable->generation));else std::fputs("null",stdout);
        std::printf(",\"admission\":%s,\"trust\":\"not_admitted\",\"application\":\"unavailable\",\"local_status\":\"available_mock\",\"radio\":\"not_activated\",\"physical_acceptance\":false}\n",expected==S::admitted?"true":"false");
    }
};
}
[[noreturn]] void product_wifi_fixture(){
    seed();
    constexpr WifiProfileRecord old{1,10},next{2,20},later{3,30};
    {
        auto f=std::make_unique<Fixture>(Fault::none,false);
        f->snapshot("missing_profile",S::idle,{},{},"unavailable");
        check(f->begin(1,1,20)==R::refused&&!f->starts&&!f->commits,"missing refusal");
    }
    bootstrap();reopen();
    auto first=std::make_unique<Fixture>();
    first->snapshot("first_run",S::idle,{},old,"idle");
    check(first->begin(1,1,20,false,false)==R::refused&&!first->starts,"invalid input");
    first->snapshot("invalid_input",S::idle,{},old,"refused");
    check(first->begin(1,1,20)==R::testing&&first->starts==1,"begin");
    first->snapshot("testing",S::testing,{},old,"testing");
    check(first->root.confirm_wifi_setup(1,true)==R::refused&&!first->commits,"before association");
    first->associate();
    first->snapshot("associated",S::testing,LinkPhase::associated,old,"testing");
    check(first->root.confirm_wifi_setup(1,true)==R::refused&&!first->commits,"before IP");
    first->address();
    first->snapshot("ip_ready",S::testing,LinkPhase::addressed,old,"testing");
    check(!first->root.wifi_network_port().context&&first->root.confirm_wifi_setup(2,true)==R::refused,"wrong session");
    first->approved=false;
    check(first->root.confirm_wifi_setup(1,true)==R::refused&&!first->commits,"no approval");
    first->approved=true;
    check(first->root.confirm_wifi_setup(1,true)==R::committed&&first->commits==1,"confirm");
    first->snapshot("profile_confirmed",S::admitted,LinkPhase::addressed,next,"committed");
    const auto old_port=first->root.wifi_network_port();
    check(old_port.current(platform_monotonic_tick()).has_value(),"old borrower");
    first->lose();
    first->snapshot("connection_lost",S::retired,{},next,"committed");
    check(!old_port.current(platform_monotonic_tick())&&first->begin(2,2,20,true)==R::refused,"retire old");
    first->snapshot("old_session_refused",S::retired,{},next,"refused");
    first->storage.close();reopen();
    {
        auto f=std::make_unique<Fixture>();
        f->snapshot("reconnect_pending",S::idle,{},next,"idle");
        check(f->begin(1,1,20,true)==R::refused&&!f->starts,"stale generation");
        f->snapshot("stale_generation_refused",S::idle,{},next,"refused");
        check(f->begin(1,2,20,true)==R::testing,"explicit restore");
        f->associate();
        f->snapshot("reconnect_associated",S::testing,LinkPhase::associated,next,"testing");
        f->address();
        f->snapshot("reconnect_ip_pending",S::testing,LinkPhase::addressed,next,"testing");
        check(!f->root.wifi_network_port().context&&f->root.confirm_wifi_setup(2,true)==R::refused&&!f->commits,"reconnect not admission");
        check(f->root.confirm_wifi_setup(1,true)==R::committed&&f->commits==1,"restore");
        check(!old_port.current(platform_monotonic_tick()),"old session after fresh root");
        f->snapshot("restored",S::admitted,LinkPhase::addressed,next,"committed");
        f->lose();
    }
    first.reset();reopen();
    {
        auto f=std::make_unique<Fixture>();
        check(f->begin(1,2,30)==R::testing&&f->root.cancel_wifi_setup(2)==R::refused,"wrong cancel");
        check(f->root.cancel_wifi_setup(1)==R::canceled&&f->stops==1&&!f->commits,"cancel");
        f->snapshot("canceled",S::canceled,{},next,"canceled");
        check(!f->events.enqueue(StationEvent::ipv4_ready,platform_monotonic_tick()),"late canceled IP");
        check(f->root.confirm_wifi_setup(1,true)==R::refused&&f->begin(2,2,30)==R::refused&&!f->commits,"canceled replay");
        f->snapshot("canceled_replay_refused",S::canceled,{},next,"refused");
    }
    reopen();
    {
        auto f=std::make_unique<Fixture>();
        check(f->begin(1,2,30)==R::testing,"foreign begin");
        constexpr std::array<std::uint8_t,3> foreign{68,69,70};
        check(!f->events.enqueue_association(foreign,platform_monotonic_tick()),"foreign association");
        check(f->root.confirm_wifi_setup(1,true)==R::canceled&&!f->commits&&f->stops==1,"foreign automatic cleanup without commit");
        check(f->root.cancel_wifi_setup(1)==R::refused,"foreign cleanup consumed");
        f->snapshot("foreign_event_refused",S::canceled,{},next,"canceled");
    }
    reopen();
    // Real SDK owner turns must consume terminal event loss immediately,
    // not leave a misleading testing state or wait for the setup deadline.
    for(unsigned stage=0;stage<3;++stage){
        auto f=std::make_unique<Fixture>();
        check(f->begin(1,2,30)==R::testing,"loss trial");
        if(stage){f->associate();check(f->raw().has_value(),"loss association");}
        if(stage==2){f->address();check(f->raw().has_value(),"loss IP");
            check(!f->events.enqueue(StationEvent::ipv4_ready,platform_monotonic_tick()),"duplicate IP retires attempt");}
        else f->lose();
        f->snapshot(stage==0?"loss_before_association":stage==1?"loss_after_association":"duplicate_ip_refused",S::canceled,{},next,"canceled");
        check(f->stops==1&&!f->commits&&!f->root.wifi_network_port().context&&
              f->root.confirm_wifi_setup(1,true)==R::refused&&f->begin(2,2,30)==R::refused,"loss consumed; no stale admission");
        f.reset();reopen();
    }
    for(auto fault:{Fault::before,Fault::after}){
        auto f=std::make_unique<Fixture>(fault);
        check(f->begin(1,2,30)==R::testing,"fault trial");
        f->associate();check(f->raw().has_value(),"fault association");f->address();
        check(f->root.confirm_wifi_setup(1,true)==R::unknown&&f->commits==1,"uncertain commit");
        // After-commit loss leaves the underlying trial bookkeeping finished;
        // explicitly retire the fixture producer before projecting the failure.
        f->lose();
        f->snapshot(fault==Fault::before?"persist_failed_before":"persist_uncertain_after",S::uncertain,{},
                    fault==Fault::before?next:later,"unknown");
        check(!f->root.wifi_network_port().context&&f->begin(2,2,30)==R::refused,"no uncertainty retry");
        f.reset();reopen();
    }
    {
        auto f=std::make_unique<Fixture>();
        f->snapshot("restart_after_uncertainty",S::idle,{},later,"idle");
        check(!f->starts&&!f->root.wifi_network_port().context,"no auto restore");
    }
    reopen();
    constexpr WifiProfileRecord newest{4,40};
    {
        auto f=std::make_unique<Fixture>(Fault::loss_after_success);
        check(f->begin(1,3,40)==R::testing,"commit loss trial");
        f->associate();check(f->raw().has_value(),"commit loss association");f->address();
        check(f->root.confirm_wifi_setup(1,true)==R::unknown&&f->commits==1,"durable successful write with lost link is uncertain");
        f->snapshot("persist_link_lost_after_commit",S::uncertain,{},newest,"unknown");
        check(!f->root.wifi_network_port().context&&f->begin(2,4,40,true)==R::refused,"no retry after changed durable selection");
    }
    reopen();
    {
        auto f=std::make_unique<Fixture>();
        check(f->begin(1,3,40,true)==R::refused&&!f->starts&&!f->commits&&!f->root.wifi_network_port().context,"fresh owner refuses old generation after interrupted intent");
        f->snapshot("restart_after_link_loss_commit",S::idle,{},newest,"refused");
    }
    check(nvs_flash_deinit_partition("thm_local")==ESP_OK&&esp_partition_file_munmap()==ESP_OK,"cleanup");
    std::puts("THERMION_PRODUCT_WIFI_JOURNEY 25/25 PASS");std::fflush(stdout);std::exit(0);
}
