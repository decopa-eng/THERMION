#include "station_trial_driver.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
#include "platform_clock.hpp"
#include <algorithm>
#include <sodium.h>
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
#include "esp_wifi.h"
#include "station_network_events.hpp"
#endif
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
struct Wipe {StationCredentials& value;~Wipe(){sodium_memzero(&value,sizeof(value));}};
bool valid_credentials(StationCredentials const& c) noexcept {
    if(!c.ssid_size||c.ssid_size>c.ssid.size()||
       c.password_size<8||c.password_size>63)return false;
    for(std::size_t i=0;i<c.ssid.size();++i)
        if((i<c.ssid_size)==(c.ssid[i]==0))return false;
    for(std::size_t i=0;i<c.password.size();++i){
        const auto byte=c.password[i];
        if(i<c.password_size){if(byte<0x20||byte>0x7e)return false;}
        else if(byte)return false;
    }
    return true;
}
}
StationCredentialSlot::~StationCredentialSlot(){close();}
bool StationCredentialSlot::valid_input(std::span<std::uint8_t const> ssid,
    std::span<std::uint8_t const> password) noexcept {
    return !ssid.empty()&&ssid.size()<=32&&password.size()>=8&&password.size()<=63&&
        std::all_of(ssid.begin(),ssid.end(),[](auto b){return b!=0;})&&
        std::all_of(password.begin(),password.end(),[](auto b){return b>=0x20&&b<=0x7e;});
}
void StationCredentialSlot::discard_before_stage(std::uint64_t profile) noexcept {
    const auto now=platform_monotonic_tick();
    const bool unused=ready_&&profile_==profile&&now&&*now>=created_&&*now<expiry_;
    close(); // always wipe before allowing another explicit local input
    if(unused)attempted_=false;
}
void StationCredentialSlot::close() noexcept {
    attempted_=true;ready_=false;profile_=0;expiry_=created_=0;
    sodium_memzero(&secret_,sizeof(secret_));
}
bool StationCredentialSlot::provision(std::uint64_t profile,std::span<std::uint8_t const> ssid,
    std::span<std::uint8_t const> password,NetworkTick duration,bool local_approval) noexcept {
    if(attempted_||!local_approval)return false;
    attempted_=true;
    if(!profile||ssid.empty()||ssid.size()>secret_.ssid.size()||
       password.size()<8||password.size()>63||!duration||duration>60000000)return false;
    const auto now=platform_monotonic_tick(),deadline=platform_deadline(now,duration);
    if(!deadline)return false;
    std::copy(ssid.begin(),ssid.end(),secret_.ssid.begin());
    std::copy(password.begin(),password.end(),secret_.password.begin());
    secret_.ssid_size=ssid.size();secret_.password_size=password.size();
    if(!valid_credentials(secret_)){close();return false;}
    profile_=profile;created_=*now;expiry_=*deadline;ready_=true;return true;
}
bool StationCredentialSlot::resolve(std::uint64_t profile,StationCredentials& output) noexcept {
    sodium_memzero(&output,sizeof(output));
    if(!ready_)return false;
    const auto now=platform_monotonic_tick();
    if(!now||*now<created_||*now>=expiry_){close();return false;}
    if(profile!=profile_)return false;
    output=secret_;
    close();return true;
}
StationCredentialSource StationCredentialSlot::port() & noexcept {
    return {this,[](void* p,std::uint64_t profile,StationCredentials& output) noexcept{
        return static_cast<StationCredentialSlot*>(p)->resolve(profile,output);
    }};
}
StationTrialDriver::~StationTrialDriver(){if(active_)(void)abort(*active_);}
std::optional<NetworkTick> StationTrialDriver::tick() const noexcept {
#ifdef THERMION_TEST_NVS
    if(test_clock_)return test_clock_(test_clock_context_);
#endif
    return platform_monotonic_tick();
}
bool StationTrialDriver::stage(WifiSetupRequest const& request) noexcept {
    if(busy_||attempted_||!request.sequence||!request.expected_generation||!request.profile)return false;
    Busy busy(busy_);attempted_=true;active_=request;
    const auto before=tick();
    if(!before||*before>=request.expiry||!credentials_.context||!credentials_.resolve||
       !radio_.context||!radio_.start||!radio_.disconnect||!witness_.context||
       !witness_.prepare||!witness_.observe||!witness_.quiescent||
       !witness_.prepare(witness_.context,request))return false;
    const auto prepared=tick();
    if(!platform_within_deadline(prepared,*before,request.expiry))return false;
    StationCredentials secret{};Wipe wipe{secret};
    if(!credentials_.resolve(credentials_.context,request.profile,secret)||!valid_credentials(secret))return false;
    const auto resolved=tick();
    if(!platform_within_deadline(resolved,*prepared,request.expiry)||
       !witness_.prepare(witness_.context,request))return false;
    const auto start=tick();
    if(!platform_within_deadline(start,*resolved,request.expiry))return false;
    started_at_=*start;
    if(witness_.arm){
        // Even a failed arm can have changed the collector. Cleanup must
        // fence it before claiming cancellation, even without radio I/O.
        arm_attempted_=true;
        if(!witness_.arm(witness_.context,request,{secret.ssid.data(),secret.ssid_size},*start))return false;
    }
    const auto armed=tick();
    if(!platform_within_deadline(armed,*start,request.expiry))return false;
    radio_attempted_=true;
    if(!radio_.start(radio_.context,secret,*armed,request.expiry))return false;
    const auto after=tick();
    if(!platform_within_deadline(after,*armed,request.expiry))return false;
    last_tick_=*after;started_=true;return true;
}
std::optional<WifiTrialEvidence> StationTrialDriver::evidence() noexcept {
    if(!active_||!started_)return {};
    // Keep the original radio/arm floor for historical event attribution,
    // and a separate monotonic floor for successive owner observations.
    // Clock failure or expiry consumes the attempt; retain active_ and
    // cleanup flags so the owner can still abort exactly once.
    const auto before=tick();
    if(!platform_within_deadline(before,last_tick_,active_->expiry)){
        started_=false;return {};
    }
    const auto trial=witness_.observe(witness_.context);
    const auto now=tick();
    if(!platform_within_deadline(now,*before,active_->expiry)){
        started_=false;return {};
    }
    last_tick_=*now;
    if(!trial||trial->request!=active_||
       !trial->network.link||!trial->network.address||
       trial->observed_at<started_at_||trial->observed_at>*now)return {};
    return trial;
}
std::optional<WifiTrialEvidence> StationTrialDriver::observe() noexcept {
    if(busy_)return {};
    Busy busy(busy_);observed_=evidence();return observed_;
}
bool StationTrialDriver::finish(WifiSetupRequest const& request) noexcept {
    if(busy_||active_!=request||!observed_)return false;
    Busy busy(busy_);
    const auto final=evidence();
    if(!final||final->request!=observed_->request||final->network!=observed_->network||
       final->observed_at!=observed_->observed_at)return false;
    active_.reset();observed_.reset();started_=false;arm_attempted_=radio_attempted_=false;return true;
}
bool StationTrialDriver::abort(WifiSetupRequest const& request) noexcept {
    if(busy_||active_!=request)return false;
    Busy busy(busy_);
    // Copy before resetting: destructor can pass an alias to active_.
    const auto exact=request;
    active_.reset();observed_.reset();started_=false;
    if(!radio_attempted_&&!arm_attempted_)return true;
    const bool disconnect=radio_attempted_;
    radio_attempted_=arm_attempted_=false;
    const bool requested=!disconnect||radio_.disconnect(radio_.context);
    const bool drained=witness_.quiescent(witness_.context,exact);
    return requested&&drained;
}
WifiTrialDriver StationTrialDriver::port() & noexcept {
    return {this,
        [](void* p,WifiSetupRequest const& r) noexcept{return static_cast<StationTrialDriver*>(p)->stage(r);},
        [](void* p) noexcept{return static_cast<StationTrialDriver*>(p)->observe();},
        [](void* p,WifiSetupRequest const& r) noexcept{return static_cast<StationTrialDriver*>(p)->finish(r);},
        [](void* p,WifiSetupRequest const& r) noexcept{return static_cast<StationTrialDriver*>(p)->abort(r);}};
}
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
namespace {
struct ConfigWipe {wifi_config_t& value;~ConfigWipe(){sodium_memzero(&value,sizeof(value));}};
bool sdk_start(void*,StationCredentials const& c,NetworkTick floor,NetworkTick deadline) noexcept {
    auto current=[&]() noexcept {
        const auto now=platform_monotonic_tick();
        if(!platform_within_deadline(now,floor,deadline))return false;
        floor=*now;return true;
    };
    if(!valid_credentials(c)||!current())return false;
    wifi_mode_t mode=WIFI_MODE_NULL;
    if(esp_wifi_get_mode(&mode)!=ESP_OK||mode!=WIFI_MODE_STA||
       !current()||esp_wifi_set_storage(WIFI_STORAGE_RAM)!=ESP_OK)return false;
    wifi_config_t config{};ConfigWipe wipe{config};
    std::copy_n(c.ssid.begin(),c.ssid_size,config.sta.ssid);
    std::copy_n(c.password.begin(),c.password_size,config.sta.password);
    config.sta.threshold.authmode=WIFI_AUTH_WPA2_PSK;
    config.sta.pmf_cfg.capable=true;
    if(!current()||esp_wifi_set_config(WIFI_IF_STA,&config)!=ESP_OK)return false;
    return current()&&esp_wifi_connect()==ESP_OK;
}
bool sdk_disconnect(void*) noexcept {return esp_wifi_disconnect()==ESP_OK;}
}
StationRadioPort sdk_station_radio() noexcept {
    static int token{};
    return {&token,sdk_start,sdk_disconnect};
}
StationTrialWitness SdkStationTrialWitness::port() & noexcept {
    return {this,
        [](void* p,WifiSetupRequest const& r) noexcept{
            auto& self=*static_cast<SdkStationTrialWitness*>(p);
            return self.events_.registered()&&self.lifecycle_.context&&self.lifecycle_.prepare&&
                self.lifecycle_.quiescent&&self.lifecycle_.prepare(self.lifecycle_.context,r);
        },
        [](void* p) noexcept{return static_cast<SdkStationTrialWitness*>(p)->events_.trial_evidence();},
        [](void* p,WifiSetupRequest const& r) noexcept{
            auto& self=*static_cast<SdkStationTrialWitness*>(p);
            (void)self.events_.stream_lost({});
            return self.lifecycle_.context&&self.lifecycle_.quiescent&&
                self.lifecycle_.quiescent(self.lifecycle_.context,r);
        },
        [](void* p,WifiSetupRequest const& r,std::span<std::uint8_t const> ssid,NetworkTick start) noexcept{
            auto& self=*static_cast<SdkStationTrialWitness*>(p);
            return self.events_.arm_trial(r,ssid,start);
        }};
}
#endif
}
#endif
