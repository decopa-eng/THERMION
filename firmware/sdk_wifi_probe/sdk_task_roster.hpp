#pragma once
#include "sdk_task_sample.hpp"

namespace thm::detail {
// Conservative single-core diagnostic admission: the cumulative retained
// task counters cannot consume more than the observed total clock budget.
// Subtract rather than sum to reject overflow as well as over-accounting.
// This does not establish exact CPU cycles, ISR attribution or task-ID trust.
inline bool valid_single_core_roster(TaskSnapshot const& s) noexcept {
    if(!s.count||s.count>s.tasks.size())return false;
    auto remaining=s.total_us;
    for(std::size_t i=0;i<s.count;++i){
        auto const& row=s.tasks[i];
        if(!row.id||row.run_us>remaining)return false;
        remaining-=row.run_us;
        for(std::size_t j=0;j<i;++j)if(row.id==s.tasks[j].id)return false;
    }
    return true;
}
}
