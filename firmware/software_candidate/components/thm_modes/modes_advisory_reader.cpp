#include "thm/native_advisory_contract.hpp"
namespace thm::candidate {
namespace {
template<class T> pa::AdvisoryPatch<T> confirm(pa::AdvisoryPatch<T> const& old,pa::AdvisoryPatch<T> const& live,
    std::uint64_t a,std::uint64_t b,NetworkTick captured,NetworkTick now,NetworkTick age) noexcept {
    if(!old||!live||!a||a!=b||old->observed_at!=live->observed_at||old->value!=live->value||
       old->observed_at>captured||old->observed_at>now||now-old->observed_at>age)return {};
    return old;
}
}
NativeAdvisory ModesAdvisoryReader::recheck(NativeAdvisory const& cached,NetworkIdentity id,TransportLane lane,pa::PrinterSession expected,
    std::optional<NetworkTick> now,NetworkTick age) const noexcept {
    auto live=source_.current(now);
    auto const& old=cached.observation;auto const& v=live.observation;
    if(!now||!age||!id.link||!id.address||id.link!=expected.link||cached.network!=id||live.network!=id||
       cached.lane!=lane||live.lane!=lane||old.identity!=expected||v.identity!=expected||!old.evaluated_at||*old.evaluated_at>*now||v.evaluated_at!=now)return {};
    pa::PrinterAdvisory result{expected,now,
        confirm(old.activity,v.activity,cached.revisions.activity,live.revisions.activity,*old.evaluated_at,*now,age),
        confirm(old.progress_permille,v.progress_permille,cached.revisions.progress,live.revisions.progress,*old.evaluated_at,*now,age),
        confirm(old.chamber_milli_c,v.chamber_milli_c,cached.revisions.chamber,live.revisions.chamber,*old.evaluated_at,*now,age)};
    return {id,lane,result,{result.activity?live.revisions.activity:0,result.progress_permille?live.revisions.progress:0,result.chamber_milli_c?live.revisions.chamber:0}};
}
}
