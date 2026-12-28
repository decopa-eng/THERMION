#include "nvs_ota_selection_journal.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
namespace thm::qualification {
namespace {
constexpr char partition[]="thm_local",space[]="ota_select",key[]="transaction";
struct Close {nvs_handle_t h;~Close(){nvs_close(h);}};
struct Busy {bool& f;explicit Busy(bool& value) noexcept:f(value){f=true;}~Busy(){f=false;}};
std::optional<OtaSelectionJournalBytes> read(nvs_handle_t h) noexcept {
    OtaSelectionJournalBytes bytes{};std::size_t size=bytes.size();
    if(nvs_get_blob(h,key,bytes.data(),&size)!=ESP_OK||size!=bytes.size())return {};
    return bytes;
}
}
std::optional<OtaSelectionJournalBytes> NvsOtaSelectionJournal::read_existing() noexcept {
    nvs_handle_t h{};
    if(nvs_open_from_partition(partition,space,NVS_READONLY,&h)!=ESP_OK||!h)return {};
    Close close{h};return read(h);
}
ManifestCommit NvsOtaSelectionJournal::replace(OtaSelectionJournalBytes const& old,
    OtaSelectionJournalBytes const& next) noexcept {
    using R=ManifestCommit;
    if(read_existing()!=old)return R::refused;
    nvs_handle_t h{};
    if(nvs_open_from_partition(partition,space,NVS_READWRITE,&h)!=ESP_OK||!h)return R::refused;
    Close close{h};
    if(read(h)!=old)return R::refused;
    if(nvs_set_blob(h,key,next.data(),next.size())!=ESP_OK||nvs_commit(h)!=ESP_OK||read(h)!=next)
        return R::unknown;
    return R::committed;
}
bool NvsOtaSelectionJournal::idle() noexcept {
    if(busy_||attempted_||terminal_)return false;
    Busy busy(busy_);
    return read_existing()==idle_selection_record();
}
ManifestCommit NvsOtaSelectionJournal::prepare(OtaStagedReceipt const& r) noexcept {
    using R=ManifestCommit;
    if(busy_||attempted_||terminal_)return R::refused;
    Busy busy(busy_);attempted_=true;
    const auto next=selection_record(r,false);
    if(!next)return R::refused;
    const auto result=replace(idle_selection_record(),*next);
    if(result==R::committed)record_=next;
    else terminal_=true;
    return result;
}
ManifestCommit NvsOtaSelectionJournal::complete(OtaStagedReceipt const& r) noexcept {
    using R=ManifestCommit;
    if(busy_||terminal_||completed_||!record_)return R::refused;
    Busy busy(busy_);
    const auto pending=selection_record(r,false),next=selection_record(r,true);
    if(!next||pending!=record_){terminal_=true;return R::refused;}
    const auto result=replace(*record_,*next);
    if(result==R::committed){record_=next;completed_=true;}
    else terminal_=true;
    return result;
}
bool NvsOtaSelectionJournal::consistent(OtaStagedReceipt const& r) noexcept {
    if(busy_||terminal_||!record_)return false;
    Busy busy(busy_);
    if(selection_record(r,completed_)!=record_||read_existing()!=record_){terminal_=true;return false;}
    return true;
}
}
#endif
