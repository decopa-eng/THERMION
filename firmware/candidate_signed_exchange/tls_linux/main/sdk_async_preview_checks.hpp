#pragma once
namespace thm::qualification { unsigned sdk_async_preview_checks(bool owner_stop);
unsigned sdk_async_preview_startup_checks(bool approved);
unsigned sdk_async_preview_wake_checks();
unsigned sdk_async_preview_retirement_checks();
unsigned sdk_async_preview_ready_checks();
unsigned sdk_async_preview_terminal_progress_checks();
unsigned sdk_async_preview_entry_checks(bool approved); }
