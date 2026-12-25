#pragma once
#include <cstdint>
using UBaseType_t=unsigned;
using configRUN_TIME_COUNTER_TYPE=std::uint64_t;
inline constexpr unsigned configNUMBER_OF_CORES=1;
enum eTaskState {eRunning,eReady,eBlocked,eSuspended,eDeleted,eInvalid};
struct TaskStatus_t {
    UBaseType_t xTaskNumber{};
    eTaskState eCurrentState{};
    configRUN_TIME_COUNTER_TYPE ulRunTimeCounter{};
};
extern "C" UBaseType_t uxTaskGetSystemState(TaskStatus_t*,UBaseType_t,configRUN_TIME_COUNTER_TYPE*);
