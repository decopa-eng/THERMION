#include "nvs_wifi_profile.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
#include <array>
#include <limits>
#include <utility>
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
constexpr char partition[]="thm_local",space[]="wifi_profile",key[]="selected";
using Bytes=std::array<std::uint8_t,20>;
template<std::size_t Pos> constexpr void write_be64(Bytes& b,std::uint64_t value) noexcept {
    static_assert(Pos+8<=Bytes{}.size());
    [&]<std::size_t... I>(std::index_sequence<I...>) noexcept {
        ((std::get<Pos+I>(b)=static_cast<std::uint8_t>(value>>((7-I)*8))),...);
    }(std::make_index_sequence<8>{});
}
template<std::size_t Pos> constexpr std::uint64_t read_be64(Bytes const& b) noexcept {
    static_assert(Pos+8<=Bytes{}.size());
    return [&]<std::size_t... I>(std::index_sequence<I...>) noexcept {
        return (std::uint64_t{} | ... | (static_cast<std::uint64_t>(std::get<Pos+I>(b))<<((7-I)*8)));
    }(std::make_index_sequence<8>{});
}
constexpr Bytes encode(WifiProfileRecord r) noexcept {
    Bytes b{'T','H','W','1'};write_be64<4>(b,r.generation);write_be64<12>(b,r.profile);return b;
}
constexpr auto vector=encode({0x8123456789abcdefULL,0xfedcba9876543210ULL});
static_assert(vector==Bytes{'T','H','W','1',0x81,0x23,0x45,0x67,0x89,0xab,0xcd,0xef,
    0xfe,0xdc,0xba,0x98,0x76,0x54,0x32,0x10});
static_assert(read_be64<4>(vector)==0x8123456789abcdefULL&&read_be64<12>(vector)==0xfedcba9876543210ULL);
// Exercise the actual mutable-buffer call form too. An unqualified get<N>
// competed with std::get through ADL and returned a single mutable byte.
static_assert([]{
    Bytes b=vector;
    return read_be64<4>(b)==0x8123456789abcdefULL&&read_be64<12>(b)==0xfedcba9876543210ULL;
}());
}
std::optional<WifiProfileRecord> NvsWifiProfileBackend::read_raw(nvs_handle_t h) noexcept {
    Bytes b{};std::size_t size=b.size();
    if(!h||nvs_get_blob(h,key,b.data(),&size)!=ESP_OK||size!=b.size()||
       b[0]!='T'||b[1]!='H'||b[2]!='W'||b[3]!='1')return {};
    WifiProfileRecord r{read_be64<4>(b),read_be64<12>(b)};
    if(!r.generation||!r.profile)return {};
    return r;
}
std::optional<WifiProfileRecord> NvsWifiProfileBackend::read_existing() noexcept {
    nvs_handle_t ro{};
    if(nvs_open_from_partition(partition,space,NVS_READONLY,&ro)!=ESP_OK||!ro)return {};
    const auto record=read_raw(ro);nvs_close(ro);return record;
}
NvsWifiProfileBackend::~NvsWifiProfileBackend(){close();}
void NvsWifiProfileBackend::close_raw() noexcept {
    if(handle_){nvs_close(handle_);handle_=0;}
}
void NvsWifiProfileBackend::close() noexcept {
    if(busy_)return;
    Busy busy(busy_);attempted_=true;close_raw();
    if(active_){
        // One best-effort cleanup only. Closing cannot confirm the result
        // to a retired borrower; no storage compensation or radio retry.
        const auto request=*active_;active_.reset();previous_.reset();
        (void)driver_.abort(driver_.context,request);
    }
}
bool NvsWifiProfileBackend::open_existing(bool approval) noexcept {
    if(busy_||attempted_||!approval||!driver_.context||!driver_.stage||
       !driver_.observe||!driver_.finish||!driver_.abort)return false;
    Busy busy(busy_);attempted_=true;
    const auto record=read_existing();
    if(!record)return false;
    nvs_handle_t rw{};
    if(nvs_open_from_partition(partition,space,NVS_READWRITE,&rw)!=ESP_OK||!rw)return false;
    handle_=rw;
    if(read_raw(rw)!=record){close_raw();return false;}
    return true;
}
std::optional<WifiProfileRecord> NvsWifiProfileBackend::read() noexcept {
    if(busy_||!handle_)return {};
    Busy busy(busy_);return read_raw(handle_);
}
bool NvsWifiProfileBackend::stage(WifiSetupRequest const& r) noexcept {
    if(busy_||!handle_||active_||!r.sequence||!r.profile||!r.expiry)return false;
    Busy busy(busy_);
    const auto old=read_raw(handle_);
    if(!old||old->generation!=r.expected_generation||(r.restore_existing?old->profile!=r.profile:old->profile==r.profile||
       old->generation==std::numeric_limits<std::uint64_t>::max()))return false;
    active_=r;previous_=old;
    // Retain the exact attempted identity even on a false stage result;
    // the owner must be able to request cleanup after partial effects.
    return driver_.stage(driver_.context,r)&&read_raw(handle_)==old;
}
std::optional<WifiTrialEvidence> NvsWifiProfileBackend::trial() noexcept {
    if(busy_||!handle_||!active_)return {};
    Busy busy(busy_);
    auto result=driver_.observe(driver_.context);
    if(!result||result->request!=active_||read_raw(handle_)!=previous_)return {};
    return result;
}
bool NvsWifiProfileBackend::commit(WifiSetupRequest const& r,WifiProfileRecord old,WifiProfileRecord next) noexcept {
    if(busy_||!handle_||active_!=r||previous_!=old||
       (r.restore_existing?(old!=next||old.profile!=r.profile):
        (old.generation==std::numeric_limits<std::uint64_t>::max()||
         next.generation!=old.generation+1||next.profile!=r.profile||
         old.profile==next.profile)))return false;
    Busy busy(busy_);
    if(read_raw(handle_)!=old)return false;
    if(r.restore_existing){
        // Fresh trial for an existing record: no flash write, no generation
        // increment. Reopen the durable reference before releasing the trial.
        close_raw();
        nvs_handle_t ro{};
        if(nvs_open_from_partition(partition,space,NVS_READONLY,&ro)!=ESP_OK||!ro)return false;
        const auto durable=read_raw(ro);nvs_close(ro);
        if(durable!=old)return false;
        nvs_handle_t rw{};
        if(nvs_open_from_partition(partition,space,NVS_READWRITE,&rw)!=ESP_OK||!rw)return false;
        handle_=rw;
        if(read_raw(handle_)!=old||!driver_.finish(driver_.context,r)){close_raw();return false;}
        active_.reset();previous_.reset();return true;
    }
    const auto bytes=encode(next);
    if(nvs_set_blob(handle_,key,bytes.data(),bytes.size())!=ESP_OK||
       nvs_commit(handle_)!=ESP_OK||read_raw(handle_)!=next){
        // Preserve active identity for exactly one trial cleanup, but no
        // further NVS access after an ambiguous write.
        close_raw();return false;
    }
    // Independently reopen after commit before finalizing the live trial.
    // Restore the original RW ownership only after exact RO and RW checks.
    close_raw();
    nvs_handle_t ro{};
    if(nvs_open_from_partition(partition,space,NVS_READONLY,&ro)!=ESP_OK||!ro)return false;
    const auto durable=read_raw(ro);nvs_close(ro);
    if(durable!=next)return false;
    nvs_handle_t rw{};
    if(nvs_open_from_partition(partition,space,NVS_READWRITE,&rw)!=ESP_OK||!rw)return false;
    handle_=rw;
    if(read_raw(handle_)!=next){close_raw();return false;}
    // Known durable new reference: never compensate or repeat the write.
    // If finish is uncertain, preserve the exact trial identity for the
    // owner's one abort/quiescence attempt, but close storage immediately.
    // The driver's abort is not allowed to rewrite or restore this record.
    if(!driver_.finish(driver_.context,r)){close_raw();return false;}
    active_.reset();previous_.reset();
    return true;
}
bool NvsWifiProfileBackend::abort(WifiSetupRequest const& r) noexcept {
    if(busy_)return false;
    Busy busy(busy_);
    if(!active_)return handle_!=0; // no staged side effect from this backend
    if(active_!=r)return false;
    const auto old=previous_;
    active_.reset();previous_.reset();
    const bool clean=driver_.abort(driver_.context,r);
    if(!clean||!handle_||read_raw(handle_)!=old){close_raw();return false;}
    return true;
}
WifiSetupBackend NvsWifiProfileBackend::backend() & noexcept {
    return {this,
        [](void* p) noexcept{return static_cast<NvsWifiProfileBackend*>(p)->read();},
        [](void* p,WifiSetupRequest const& r) noexcept{return static_cast<NvsWifiProfileBackend*>(p)->stage(r);},
        [](void* p) noexcept{return static_cast<NvsWifiProfileBackend*>(p)->trial();},
        [](void* p,WifiSetupRequest const& r,WifiProfileRecord old,WifiProfileRecord next) noexcept{
            return static_cast<NvsWifiProfileBackend*>(p)->commit(r,old,next);
        },
        [](void* p,WifiSetupRequest const& r) noexcept{return static_cast<NvsWifiProfileBackend*>(p)->abort(r);}};
}
}
#endif
