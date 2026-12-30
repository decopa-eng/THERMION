#pragma once
// Actual SDK Linux one-shot FreeRTOS task qualification, never target-run.
namespace thm::qualification {
unsigned sdk_web_worker_task_checks(bool owner_stop=true);
unsigned sdk_web_worker_launch_checks(char const* mode);
}
