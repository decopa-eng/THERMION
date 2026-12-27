#include "thm/maintenance_config_owner.hpp"
#include <limits>
namespace thm::candidate {
bool MaintenanceConfigOwner::readable(MaintenanceConfigRecord r) const noexcept {
    return r.generation&&plan_.candidate_reader.accepts(r.schema)&&plan_.rollback_reader.accepts(r.schema);
}
bool MaintenanceConfigOwner::clock(std::optional<Tick> now) noexcept {
    if(terminal_||!now||(last_now_&&*now<*last_now_)){terminal_=true;current_.reset();return false;}
    last_now_=now;return true;
}
bool MaintenanceConfigOwner::reload(std::optional<Tick> now) noexcept {
    current_.reset();
    if(!clock(now)||!storage_.context||!storage_.read)return false;
    auto r=storage_.read(storage_.context);
    if(!r||!readable(*r))return false;
    if(watermark_&&(r->generation<watermark_->generation||
       (r->generation==watermark_->generation&&*r!=*watermark_)))return false;
    watermark_=current_=r;return true;
}
MigrationCommit MaintenanceConfigOwner::migrate(std::uint64_t expected,bool authorized,std::optional<Tick> now) noexcept {
    if(!clock(now)||!current_||!authorized||!storage_.replace||!storage_.read||current_->generation!=expected||
       expected==std::numeric_limits<std::uint64_t>::max())return MigrationCommit::refused;
    auto old=*current_;
    if(storage_.read(storage_.context)!=current_){current_.reset();return MigrationCommit::refused;}
    if(old.schema==plan_.target_schema)return MigrationCommit::refused;
    auto next=old;++next.generation;next.schema=plan_.target_schema;
    if(!readable(next))return MigrationCommit::refused;
    current_.reset();
    auto result=storage_.replace(storage_.context,old,next);
    if(result!=MigrationCommit::committed)return result==MigrationCommit::refused?result:MigrationCommit::uncertain;
    // Only exact readback establishes committed state. Retain old watermark
    // until confirmed; do not automatically retry an uncertain operation.
    if(!reload(now)||current_!=next){current_.reset();return MigrationCommit::uncertain;}
    return MigrationCommit::committed;
}
bool MaintenanceConfigOwner::compatible(UpdateRequest const& r,std::optional<Tick> now) noexcept {
    if(!clock(now)||!current_||!storage_.context||!storage_.read)return false;
    auto live=storage_.read(storage_.context);
    if(live!=current_){current_.reset();return false;}
    return r.image==plan_.image&&r.rollback==plan_.rollback&&
        current_->generation==r.intent.config_generation&&current_->schema==plan_.target_schema&&readable(*current_);
}
MaintenanceConfigPort MaintenanceConfigOwner::port() & noexcept {
    return {this,[](void* p,UpdateRequest const& r,std::optional<Tick> now) noexcept{
        return static_cast<MaintenanceConfigOwner*>(p)->compatible(r,now);
    }};
}
}
