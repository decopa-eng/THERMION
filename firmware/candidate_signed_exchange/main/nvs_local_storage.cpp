#include "nvs_local_storage.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
#include <array>
#include <limits>
#include <type_traits>
#include <utility>
namespace thm::qualification {
namespace {
struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
// Versioned canonical big-endian records. NVS integrity is not
// cryptographic authentication or rollback-resistant storage.
constexpr char partition[]="thm_local",space[]="records",pref_key[]="preferences",fault_key[]="fault_history";
using PrefBytes=std::array<std::uint8_t,18>;
using FaultBytes=std::array<std::uint8_t,28>;
// Field offsets and extents are compile-time invariants. Expand fixed
// byte indices rather than passing a runtime offset to a generic loop:
// the size-optimized RISC-V compiler diagnosed mismatched array extents.
template<std::size_t Pos,std::size_t N,class U>
constexpr void put(std::array<std::uint8_t,N>& b,U value) noexcept {
    static_assert(std::is_unsigned_v<U> && Pos<=N && sizeof(U)<=N-Pos);
    [&]<std::size_t... I>(std::index_sequence<I...>) noexcept {
        ((std::get<Pos+I>(b)=static_cast<std::uint8_t>(value>>((sizeof(U)-1-I)*8))),...);
    }(std::make_index_sequence<sizeof(U)>{});
}
template<class U,std::size_t Pos,std::size_t N>
constexpr U get(std::array<std::uint8_t,N> const& b) noexcept {
    static_assert(std::is_unsigned_v<U> && Pos<=N && sizeof(U)<=N-Pos);
    return [&]<std::size_t... I>(std::index_sequence<I...>) noexcept {
        return static_cast<U>((U{} | ... | (static_cast<U>(std::get<Pos+I>(b))<<((sizeof(U)-1-I)*8))));
    }(std::make_index_sequence<sizeof(U)>{});
}
constexpr bool valid(MockConfigRecord const& r) noexcept {
    return r.schema==mock_config_schema&&r.generation&&r.preferences.detail_level<=3&&
        (r.preferences.display_enabled||r.preferences.detail_level==0);
}
constexpr PrefBytes encode(MockConfigRecord const& r) noexcept {
    PrefBytes b{'T','H','P','1'};put<4>(b,r.schema);put<8>(b,r.generation);
    b[16]=r.preferences.display_enabled?1U:0U;b[17]=r.preferences.detail_level;return b;
}
constexpr FaultBytes encode(FaultRecord const& r) noexcept {
    FaultBytes b{'T','H','F','1'};put<4>(b,r.schema);put<8>(b,r.domain);
    put<16>(b,r.revision);put<24>(b,r.reasons);return b;
}
// Canonical byte layout is unchanged, including high-bit fields and the
// final fault-mask byte. Both host and target compile these assertions.
static_assert(encode(MockConfigRecord{1,0x8123456789abcdefULL,{true,3}})==
    PrefBytes{'T','H','P','1',0,0,0,1,0x81,0x23,0x45,0x67,0x89,0xab,0xcd,0xef,1,3});
constexpr auto fault_vector=encode(FaultRecord{1,0x8123456789abcdefULL,0xfedcba9876543210ULL,0x001abcdeU});
static_assert(fault_vector==FaultBytes{'T','H','F','1',0,0,0,1,0x81,0x23,0x45,0x67,0x89,0xab,0xcd,0xef,
    0xfe,0xdc,0xba,0x98,0x76,0x54,0x32,0x10,0,0x1a,0xbc,0xde});
static_assert(get<std::uint64_t,8>(fault_vector)==0x8123456789abcdefULL&&
    get<std::uint64_t,16>(fault_vector)==0xfedcba9876543210ULL&&
    get<MockFaultMask,24>(fault_vector)==0x001abcdeU);
template<class B> bool read_blob(nvs_handle_t h,char const* key,B& b,std::size_t& size) noexcept {
    size=b.size();return h&&nvs_get_blob(h,key,b.data(),&size)==ESP_OK;
}
template<class B> bool write_blob(nvs_handle_t h,char const* key,B const& b) noexcept {
    return nvs_set_blob(h,key,b.data(),b.size())==ESP_OK&&nvs_commit(h)==ESP_OK;
}
}
ConfigRead NvsLocalStorage::read_config_raw(nvs_handle_t h) const noexcept {
    PrefBytes b{};std::size_t size{};
    if(!read_blob(h,pref_key,b,size))return {};
    if(size!=b.size()||b[0]!='T'||b[1]!='H'||b[2]!='P'||b[3]!='1'||b[16]>1)
        return {ConfigReadStatus::corrupt,{}};
    MockConfigRecord r{get<std::uint32_t,4>(b),get<std::uint64_t,8>(b),{b[16]==1,b[17]}};
    return valid(r)?ConfigRead{ConfigReadStatus::record,r}:ConfigRead{ConfigReadStatus::corrupt,{}};
}
FaultRead NvsLocalStorage::read_fault_raw(nvs_handle_t h) const noexcept {
    FaultBytes b{};std::size_t size{};
    if(!read_blob(h,fault_key,b,size))return {};
    if(size!=b.size()||b[0]!='T'||b[1]!='H'||b[2]!='F'||b[3]!='1')
        return {ConfigReadStatus::corrupt,{}};
    FaultRecord r{get<std::uint32_t,4>(b),get<std::uint64_t,8>(b),get<std::uint64_t,16>(b),get<MockFaultMask,24>(b)};
    return valid_fault_record(r,domain_)?FaultRead{ConfigReadStatus::record,r}:FaultRead{ConfigReadStatus::corrupt,{}};
}
NvsLocalStorage::~NvsLocalStorage(){close();}
void NvsLocalStorage::close_raw() noexcept {
    if(handle_){nvs_close(handle_);handle_=0;}
}
void NvsLocalStorage::close() noexcept {
    if(busy_)return;
    Busy busy(busy_);attempted_=true;close_raw();
}
bool NvsLocalStorage::open_existing(bool approval) noexcept {
    if(busy_||attempted_||!approval||!domain_)return false;
    Busy busy(busy_);attempted_=true;
    nvs_handle_t ro{};
    if(nvs_open_from_partition(partition,space,NVS_READONLY,&ro)!=ESP_OK||!ro)return false;
    const auto pref=read_config_raw(ro);const auto fault=read_fault_raw(ro);
    nvs_close(ro);
    if(!pref.value||!fault.value)return false;
    // Exclusivity contract forbids namespace changes between these opens.
    nvs_handle_t rw{};
    if(nvs_open_from_partition(partition,space,NVS_READWRITE,&rw)!=ESP_OK||!rw)return false;
    handle_=rw;
    if(read_config_raw(rw).value!=pref.value||read_fault_raw(rw).value!=fault.value){
        close_raw();return false;
    }
    return true;
}
ConfigRead NvsLocalStorage::read_config() noexcept {
    if(busy_||!handle_)return {};
    Busy busy(busy_);return read_config_raw(handle_);
}
FaultRead NvsLocalStorage::read_fault() noexcept {
    if(busy_||!handle_)return {};
    Busy busy(busy_);return read_fault_raw(handle_);
}
ConfigCommit NvsLocalStorage::replace_config(MockConfigRecord const& old,MockConfigRecord const& next) noexcept {
    if(busy_||!handle_)return ConfigCommit::not_committed;
    Busy busy(busy_);
    if(!valid(old)||!valid(next)||old.generation==std::numeric_limits<std::uint64_t>::max()||
       next.generation!=old.generation+1||old.preferences==next.preferences||
       read_config_raw(handle_).value!=old)return ConfigCommit::not_committed;
    if(!write_blob(handle_,pref_key,encode(next))||read_config_raw(handle_).value!=next){
        // An unsuccessful SDK write/commit is ambiguous. Close the handle
        // before any later read can see uncommitted state or retry it.
        close_raw();return ConfigCommit::unknown;
    }
    return ConfigCommit::committed;
}
ConfigCommit NvsLocalStorage::replace_fault(FaultRecord const& old,FaultRecord const& next) noexcept {
    if(busy_||!handle_)return ConfigCommit::not_committed;
    Busy busy(busy_);
    if(!valid_fault_record(old,domain_)||!valid_fault_record(next,domain_)||
       old.revision==std::numeric_limits<std::uint64_t>::max()||next.revision!=old.revision+1||
       old.reasons==next.reasons||(old.reasons&~next.reasons)!=0||
       read_fault_raw(handle_).value!=old)return ConfigCommit::not_committed;
    if(!write_blob(handle_,fault_key,encode(next))||read_fault_raw(handle_).value!=next){
        close_raw();return ConfigCommit::unknown;
    }
    return ConfigCommit::committed;
}
ConfigStoragePort NvsLocalStorage::preferences() & noexcept {
    return {this,[](void* p) noexcept{return static_cast<NvsLocalStorage*>(p)->read_config();},
        [](void* p,MockConfigRecord const& a,MockConfigRecord const& b) noexcept{
            return static_cast<NvsLocalStorage*>(p)->replace_config(a,b);
        }};
}
FaultStoragePort NvsLocalStorage::faults() & noexcept {
    return {this,[](void* p) noexcept{return static_cast<NvsLocalStorage*>(p)->read_fault();},
        [](void* p,FaultRecord const& a,FaultRecord const& b) noexcept{
            return static_cast<NvsLocalStorage*>(p)->replace_fault(a,b);
        }};
}
}
#endif
