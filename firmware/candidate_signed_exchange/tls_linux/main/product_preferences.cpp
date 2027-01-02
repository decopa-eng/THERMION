#include "product_preferences.hpp"
#include "nvs_local_storage.hpp"
#include "selected_local_presentation.hpp"
#include "thm/mock_config.hpp"
#include "nvs_flash.h"
#include "esp_private/partition_linux.h"
#include <array>
#include <optional>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <unistd.h>

namespace {
using namespace thm;
using namespace thm::qualification;
constexpr std::uint64_t domain=17;
[[noreturn]] void fail(char const* why){
    std::fprintf(stderr,"THERMION_PREFERENCE_FAIL %s\n",why);std::exit(1);
}
void check(bool ok,char const* why){if(!ok)fail(why);}
void seed(){
    // Pinned SDK Linux private emulation API only. The browser harness
    // copies the actual generated partition table into the private fixture
    // cwd; BUILD_DIR embedded at compile time belongs to the CI container.
    auto* mapping=esp_partition_get_file_mmap_ctrl_input();
    constexpr char table[]="partition-table.bin";
    check(mapping&&mapping->flash_file_name[0]=='\0'&&mapping->partition_file_name[0]=='\0'&&
          mapping->flash_file_size==0&&sizeof(table)<=sizeof(mapping->partition_file_name),"mapping input");
    std::memcpy(mapping->partition_file_name,table,sizeof table);
    mapping->remove_dump=true;
    check(nvs_flash_init_partition("thm_local")==ESP_OK,"init");
    nvs_handle_t h{};
    check(nvs_open_from_partition("thm_local","records",NVS_READONLY,&h)==ESP_ERR_NVS_NOT_FOUND,"not empty");
    check(nvs_open_from_partition("thm_local","records",NVS_READWRITE,&h)==ESP_OK&&h,"seed open");
    constexpr std::array<std::uint8_t,18> pref{'T','H','P','1',0,0,0,1,0,0,0,0,0,0,0,1,1,1};
    constexpr std::array<std::uint8_t,28> fault{'T','H','F','1',0,0,0,1,0,0,0,0,0,0,0,17,0,0,0,0,0,0,0,1,0,0,0,1};
    check(nvs_set_blob(h,"preferences",pref.data(),pref.size())==ESP_OK&&
          nvs_set_blob(h,"fault_history",fault.data(),fault.size())==ESP_OK&&nvs_commit(h)==ESP_OK,"seed");
    nvs_close(h);
}
void reopen(){
    check(nvs_flash_deinit_partition("thm_local")==ESP_OK&&nvs_flash_init_partition("thm_local")==ESP_OK,"reopen");
}
// Additional S14 malformed-record cases are bounded, named fixture-only
// injections. Neither the real product nor the browser supplies raw bytes.
struct InvalidPreference {
    std::array<std::uint8_t,19> bytes{'T','H','P','1',0,0,0,1,0,0,0,0,0,0,0,5,1,1,0};
    std::size_t size{18};
};
std::optional<InvalidPreference> malformed_preference(std::string_view request){
    InvalidPreference a;
    if(request=="short_record")a.size=17;
    else if(request=="long_record")a.size=19;
    else if(request=="foreign_magic")a.bytes[3]='2';
    else if(request=="zero_generation")a.bytes[15]=0;
    else if(request=="disabled_detail")a.bytes[16]=0;
    else return {};
    return a;
}
void inject_malformed(InvalidPreference const& a){
    nvs_handle_t h{};
    check(nvs_open_from_partition("thm_local","records",NVS_READWRITE,&h)==ESP_OK&&h,"S14 fixture open");
    check(nvs_set_blob(h,"preferences",a.bytes.data(),a.size)==ESP_OK&&nvs_commit(h)==ESP_OK,"S14 isolated malformed fixture");
    nvs_close(h);
}
void assert_malformed_unchanged(InvalidPreference const& a){
    // Reopen the emulated partition after the actual refusal; prove no
    // migration, repair, erase or change to the separate fault history.
    reopen();
    nvs_handle_t h{};
    check(nvs_open_from_partition("thm_local","records",NVS_READONLY,&h)==ESP_OK&&h,"S14 readback");
    std::array<std::uint8_t,19> bytes{};std::size_t size=bytes.size();
    check(nvs_get_blob(h,"preferences",bytes.data(),&size)==ESP_OK&&size==a.size&&
          std::memcmp(bytes.data(),a.bytes.data(),size)==0,"S14 malformed bytes unchanged");
    constexpr std::array<std::uint8_t,28> expected{'T','H','F','1',0,0,0,1,0,0,0,0,0,0,0,17,0,0,0,0,0,0,0,1,0,0,0,1};
    std::array<std::uint8_t,28> fault{};size=fault.size();
    check(nvs_get_blob(h,"fault_history",fault.data(),&size)==ESP_OK&&size==fault.size()&&fault==expected,"S14 independent fault history unchanged");
    nvs_close(h);
}
// Explicit interruption before or after the genuine SDK storage callback.
// No fabricated successful confirmation; an unknown result remains unknown.
enum class Injection {none,before,after,notification_loss};
struct Owner {
    ConfigStoragePort storage;
    Injection injection;
    unsigned writes{};
    ConfigOutcome outcome{};
    MockConfig config;
    explicit Owner(ConfigStoragePort p,Injection i):storage(p),injection(i),config(ConfigStoragePort{this,
        [](void* ptr) noexcept {
            auto& a=*static_cast<Owner*>(ptr);return a.storage.read(a.storage.context);
        },[](void* ptr,MockConfigRecord const& old,MockConfigRecord const& next) noexcept {
            auto& a=*static_cast<Owner*>(ptr);++a.writes;
            if(a.injection==Injection::before)return ConfigCommit::unknown;
            const auto r=a.storage.commit(a.storage.context,old,next);
            return a.injection==Injection::after?ConfigCommit::unknown:r;
        }}){}
    SelectedLocalPreferencesPort port() noexcept {
        return {this,[](void* ptr) noexcept{return static_cast<Owner*>(ptr)->config.reload();},
            [](void* ptr,ConfigUpdate const& r) noexcept {
                auto& a=*static_cast<Owner*>(ptr);return a.outcome=a.config.update(r);
            }};
    }
};
struct Command {bool write{};std::uint64_t generation{};unsigned detail{};};
bool parse(std::string_view s,Command& c){
    if(s=="read")return true;
    if(!s.starts_with("save "))return false;
    s.remove_prefix(5);
    const auto space=s.find(' ');
    if(space==s.npos||!space||s.size()!=space+2)return false;
    const auto end=s.data()+space;
    const auto r=std::from_chars(s.data(),end,c.generation);
    if(r.ec!=std::errc{}||r.ptr!=end||!c.generation||c.generation>9007199254740990ULL||
       s[0]=='0'||s.back()<'0'||s.back()>'9')return false;
    c.detail=static_cast<unsigned>(s.back()-'0');c.write=true;return true;
}
void response(Command c,bool valid,Injection inj,bool unavailable,bool wrong_domain,std::FILE* out){
    // Construct and retire a new owner for each operation. The prior NVS
    // handle is closed and partition reinitialized; no process-memory state
    // or operational intent is restored. Fault record must remain identical.
    reopen();
    NvsLocalStorage storage(wrong_domain?domain+1:domain);
    const bool opened=!unavailable&&storage.open_existing(true);
    Owner owner(storage.preferences(),inj);
    SelectedLocalPanel panel(opened?owner.port():SelectedLocalPreferencesPort{});
    check(panel.open(SelectedLocalPage::settings),"open local settings");
    auto status=panel.refresh();
    if(valid&&c.write&&status==ConfigStatus::loaded){
        status= c.detail<=3 ? panel.save({c.generation,{true,static_cast<std::uint8_t>(c.detail)},true})
                            : panel.save({c.generation,{true,4},true});
    }
    if(!valid)status=ConfigStatus::invalid_preferences;
    auto record=valid?panel.confirmed():std::optional<MockConfigRecord>{};
    // Failure must never display the old record as an accepted edit.
    if(status!=ConfigStatus::loaded&&status!=ConfigStatus::committed&&status!=ConfigStatus::unchanged&&
       status!=ConfigStatus::not_committed)record.reset();
    const bool accepted=valid&&c.write&&owner.outcome.accepted;
    const bool durable=record.has_value();
    bool notified=false;
    if(durable&&inj!=Injection::notification_loss){
        const auto screen=panel.screen(SelectedStatus::mock_denial_observed);
        constexpr char const* detail[]{"detail=0","detail=1","detail=2","detail=3"};
        check(screen.first&&std::strcmp(screen.first,local_preference_field(status))==0&&
              std::strcmp(screen.second,"display_preference=enabled_mock")==0&&
              std::strcmp(screen.third,detail[record->preferences.detail_level])==0,"local parity");
        // Actual synchronous local presentation delivery to the bounded
        // SDK fixture console sink. Confirmation of NVS is independent of
        // delivery; a sink failure or suppressed delivery is not success.
        const int printed=std::printf("THERMION_PREFERENCE_LOCAL_DELIVERY %llu %u %s\n",
            static_cast<unsigned long long>(record->generation),
            static_cast<unsigned>(record->preferences.detail_level),local_preference_field(status)+12);
        notified=printed>0&&std::fflush(stdout)==0&&!std::ferror(stdout);
    }
    if(opened){
        const auto f=storage.faults();
        check(f.read(f.context).value==FaultRecord{1,domain,1,1},"fault history changed");
    }
    check(owner.writes<=1&&(!accepted||c.write),"single commit");
    // Notification represents the local presentation delivery, not receipt
    // of a browser response. Lost delivery is separately visible; no retry.
    const char* label=local_preference_field(status)+12;
    const auto boolean=[](bool b){return b?"true":"false";};
    std::fprintf(out,"{\"schema\":1,\"scope\":\"sdk_nvs_fixture\",\"state\":\"%s\",\"accepted\":%s,\"durable\":%s,\"notified\":%s,\"generation\":",
                 label,boolean(accepted),boolean(durable),boolean(notified));
    if(record)std::fprintf(out,"%llu,\"detail\":%u}\n",static_cast<unsigned long long>(record->generation),static_cast<unsigned>(record->preferences.detail_level));
    else std::fputs("null,\"detail\":null}\n",out);
    check(std::fflush(out)==0&&!std::ferror(out),"output");
}
}
[[noreturn]] void product_preferences_fixture(){
    seed();
    unsigned malformed_cases=0;
    // Private test directory mailbox: serialized bounded regular files only.
    // Browser requests are translated by the closed loopback harness; no
    // socket/listener/credentials/device access exists in this SDK fixture.
    for(unsigned tick=0;tick<12000;++tick){
        if(auto* in=std::fopen("preference.request","rb")){
            char bytes[80]{};
            const auto n=std::fread(bytes,1,sizeof bytes,in);
            check(!std::ferror(in)&&std::fclose(in)==0&&unlink("preference.request")==0,"request");
            std::string_view s(bytes,n);
            if(s=="stop"){
                if(malformed_cases==5)std::puts("THERMION_PREFERENCES_SCHEMA_RESTART 5/5 PASS");
                check(nvs_flash_deinit_partition("thm_local")==ESP_OK&&esp_partition_file_munmap()==ESP_OK,"cleanup");
                std::exit(0);
            }
            Injection inj=Injection::none;bool unavailable=false,wrong_domain=false;
            const auto malformed=malformed_preference(s);
            // Private test fault lane: never constructed from HTTP input.
            if(malformed){inject_malformed(*malformed);s="read";}
            else if(s.starts_with("before ")){inj=Injection::before;s.remove_prefix(7);}
            else if(s.starts_with("after ")){inj=Injection::after;s.remove_prefix(6);}
            else if(s.starts_with("lost ")){inj=Injection::notification_loss;s.remove_prefix(5);}
            else if(s=="unavailable"){unavailable=true;s="read";}
            else if(s=="wrong_domain"){wrong_domain=true;s="read";}
            else if(s=="corrupt_schema"){
                // Explicitly replace one emulated fixture
                // record with a foreign schema. No repair or erase path.
                nvs_handle_t h{};
                constexpr std::array<std::uint8_t,18> invalid{'T','H','P','1',0,0,0,2,0,0,0,0,0,0,0,5,1,1};
                check(nvs_open_from_partition("thm_local","records",NVS_READWRITE,&h)==ESP_OK&&h,"corrupt fixture open");
                check(nvs_set_blob(h,"preferences",invalid.data(),invalid.size())==ESP_OK&&nvs_commit(h)==ESP_OK,"corrupt fixture write");
                nvs_close(h);s="read";
            }
            Command c{};const bool valid=n<sizeof bytes&&parse(s,c);
            auto* out=std::fopen("preference.pending","wb");check(out!=nullptr,"response open");
            response(c,valid,inj,unavailable,wrong_domain,out);
            if(malformed){assert_malformed_unchanged(*malformed);++malformed_cases;}
            check(std::fclose(out)==0&&std::rename("preference.pending","preference.response")==0,"publish");
        }
        const timespec pause{0,10000000};(void)nanosleep(&pause,nullptr);
    }
    fail("fixture deadline");
}
