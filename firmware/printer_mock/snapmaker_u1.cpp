#include "snapmaker_u1.hpp"

namespace thm::printer_mock {
bool U1Observer::begin(Context const& c,U1Qualification const& q,std::uint64_t now) noexcept {
    if(context_){
        // Advance the existing session clock without constructing field views.
        // Empty patches do not change either observation slot.
        auto const result=observer_.apply(context_->session,Patch{},now);
        if(result.job!=FieldResult::omitted||result.chamber_temperature!=FieldResult::omitted)
            retire();
        return false;
    }
    if(q.session!=c.session||q.family!=SnapmakerFamily::u1||
       q.dialect!=SnapmakerDialect::moonraker_query||q.qualified!=Evidence::verified||
       q.object_inventory!=Evidence::verified||
       c.supported.chamber_temperature!=(q.selected_sensor!=0))return false;
    if(!observer_.begin(c,now))return false;
    context_=c;selected_sensor_=q.selected_sensor;last_request_=0;
    return true;
}
void U1Observer::retire() noexcept {
    observer_.retire();context_.reset();selected_sensor_=0;last_request_=0;
}
U1Result U1Observer::apply(U1Query const& q,std::uint64_t now) noexcept {
    // Ignore unrelated epochs before accessing local time.
    if(!context_||q.session!=context_->session)return U1Result::ignored;
    if(!observer_.observe(now).session){retire();return U1Result::retired;}
    auto const cap=context_->supported;
    auto const& p=q.fields;
    // A query missing a requested supported field cannot be treated as a
    // complete snapshot. Subscription/cache deltas are outside this witness.
    if(!q.request_id||q.request_id<=last_request_||q.correlated!=Evidence::verified||
       q.ready!=Evidence::verified||q.complete_query!=Evidence::verified||
       (cap.job&&(!p.print_stats_state||p.print_stats_state->sequence!=q.request_id))||
       (cap.chamber_temperature&&(!p.temperature_celsius||
        p.temperature_sensor!=selected_sensor_||p.temperature_celsius->sequence!=q.request_id))){
        retire();return U1Result::retired;
    }
    auto mapped=map_moonraker(p,selected_sensor_);
    if(!cap.job)mapped.job.reset();
    if(!cap.chamber_temperature)mapped.chamber_millicelsius.reset();
    auto const result=observer_.apply(q.session,mapped,now);
    if((cap.job&&result.job==FieldResult::ignored)||
       (cap.chamber_temperature&&result.chamber_temperature==FieldResult::ignored)){
        retire();return U1Result::retired;
    }
    last_request_=q.request_id;
    return U1Result::observed;
}
View U1Observer::observe(std::uint64_t now) noexcept {
    auto const v=observer_.observe(now);
    if(!v.session){retire();return {};}
    return v;
}
}
