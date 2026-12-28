#include "nvs_boot_runtime.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
#include <limits>
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy {bool& flag;explicit Busy(bool& f) noexcept:flag(f){flag=true;}~Busy(){flag=false;}};
constexpr char partition[]="thm_local",space[]="boot_epoch",key[]="generation";
using Bytes=std::array<std::uint8_t,20>;
constexpr Bytes encode_epoch(std::uint64_t domain,std::uint64_t generation) noexcept {
    Bytes b{'T','H','E','1'};
    for(std::size_t i=0;i<8;++i){
        b[4+i]=static_cast<std::uint8_t>(domain>>((7-i)*8));
        b[12+i]=static_cast<std::uint8_t>(generation>>((7-i)*8));
    }
    return b;
}
constexpr std::uint64_t read_epoch_field(Bytes const& b,std::size_t offset) noexcept {
    std::uint64_t v{};
    for(std::size_t i=0;i<8;++i)v=(v<<8)|b[offset+i];
    return v;
}
static_assert([]{
    auto b=encode_epoch(0x8123456789abcdefULL,0xfedcba9876543210ULL);
    return b==Bytes{'T','H','E','1',0x81,0x23,0x45,0x67,0x89,0xab,0xcd,0xef,
        0xfe,0xdc,0xba,0x98,0x76,0x54,0x32,0x10}&&
        read_epoch_field(b,4)==0x8123456789abcdefULL&&read_epoch_field(b,12)==0xfedcba9876543210ULL;
}());
}
std::optional<std::uint64_t> NvsBootRuntime::read_epoch(nvs_handle_t h) const noexcept {
    Bytes b{};std::size_t size=b.size();
    if(!h||nvs_get_blob(h,key,b.data(),&size)!=ESP_OK||size!=b.size()||
       b[0]!='T'||b[1]!='H'||b[2]!='E'||b[3]!='1'||read_epoch_field(b,4)!=domain_)return {};
    const auto generation=read_epoch_field(b,12);
    if(!generation)return {};
    return generation;
}
NvsBootRuntime::~NvsBootRuntime(){close();}
void NvsBootRuntime::close_raw() noexcept {
    generation_.reset();
    if(handle_){nvs_close(handle_);handle_=0;}
}
void NvsBootRuntime::close() noexcept {
    if(busy_)return;
    Busy busy(busy_);attempted_=true;close_raw();
}
bool NvsBootRuntime::reserve(std::uint64_t expected,bool approval) noexcept {
    if(busy_||attempted_||!approval||!domain_||!expected||
       expected==std::numeric_limits<std::uint64_t>::max())return false;
    Busy busy(busy_);attempted_=true;
    nvs_handle_t ro{};
    if(nvs_open_from_partition(partition,space,NVS_READONLY,&ro)!=ESP_OK||!ro)return false;
    const auto old=read_epoch(ro);nvs_close(ro);
    if(old!=expected)return false;
    nvs_handle_t rw{};
    if(nvs_open_from_partition(partition,space,NVS_READWRITE,&rw)!=ESP_OK||!rw)return false;
    handle_=rw;
    if(read_epoch(rw)!=expected){close_raw();return false;}
    const auto next=expected+1;
    const auto bytes=encode_epoch(domain_,next);
    if(nvs_set_blob(rw,key,bytes.data(),bytes.size())!=ESP_OK||nvs_commit(rw)!=ESP_OK||
       read_epoch(rw)!=next){close_raw();return false;}
    // A same-handle read is not sufficient evidence of durable state.
    // Keep only a newly opened read-only handle for the runtime witness.
    close_raw();
    nvs_handle_t verified{};
    if(nvs_open_from_partition(partition,space,NVS_READONLY,&verified)!=ESP_OK||!verified)return false;
    handle_=verified;
    if(read_epoch(handle_)!=next){close_raw();return false;}
    generation_=next;return true;
}
std::optional<std::uint64_t> NvsBootRuntime::generation() noexcept {
    if(busy_||!generation_||!handle_)return {};
    Busy busy(busy_);
    if(read_epoch(handle_)!=generation_){close_raw();return {};}
    return generation_;
}
std::optional<BootEvidence> NvsBootRuntime::observe(BootPartitionObservation const& measured,
    CandidateImage const& image) noexcept {
    if(busy_||!generation_||!handle_||!independent_.context||!independent_.read||
       image.target!=measured.slot||image.layout!=measured.layout||!known_digest(image.digest))return {};
    Busy busy(busy_);
    if(read_epoch(handle_)!=generation_){close_raw();return {};}
    const auto evidence=independent_.read(independent_.context,measured,image);
    // Re-read even on refusal: an authority callback cannot change the
    // persistent generation and still leave the local witness available.
    if(read_epoch(handle_)!=generation_){close_raw();return {};}
    if(!evidence||evidence->running!=BootIdentity{*generation_,image.target,image.digest}||
       evidence->observed_at!=measured.observed_at)return {};
    return evidence; // signed adapter and SDK observer perform remaining checks
}
BootRuntimeWitness NvsBootRuntime::witness() & noexcept {
    return {this,[](void* p,BootPartitionObservation const& m,CandidateImage const& image) noexcept {
        return static_cast<NvsBootRuntime*>(p)->observe(m,image);
    }};
}
}
#endif
