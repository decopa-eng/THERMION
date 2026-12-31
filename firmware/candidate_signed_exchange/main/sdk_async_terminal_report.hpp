#pragma once
#include "web_async_preview.hpp"
#include <array>
#include <charconv>
#include <cstdio>
#include <optional>
#include <string_view>
namespace thm::qualification {
enum class SdkAsyncWorkerDisposition : std::uint8_t { pending, released, uncertain };
struct SdkAsyncPreviewTerminalDiagnostic {
    AsyncPreviewTicketDisposition ticket{};
    SdkAsyncWorkerDisposition worker{SdkAsyncWorkerDisposition::uncertain};
    std::optional<std::uint32_t> minimum_untouched_stack_bytes{};
    bool operator==(SdkAsyncPreviewTerminalDiagnostic const&) const noexcept=default;
};
enum class SdkAsyncTerminalPresentation : std::uint8_t { unavailable, published, failed };
// Fixed-format local diagnostic only. No ticket ID, payload, user text,
// physical or networking state; explicitly no task-reaping claim.
class SdkAsyncTerminalReport final {
    std::array<char,128> bytes_{};
    std::size_t size_{};
    [[nodiscard]] bool append(std::string_view text) noexcept {
        if(text.size()>bytes_.size()-size_)return false;
        for(char c:text)bytes_[size_++]=c;
        return true;
    }
public:
    [[nodiscard]] std::string_view text() const noexcept {return {bytes_.data(),size_};}
    [[nodiscard]] static std::optional<SdkAsyncTerminalReport> format(
        SdkAsyncPreviewTerminalDiagnostic const& diagnostic) noexcept {
        std::string_view ticket,worker;
        switch(diagnostic.ticket){
        case AsyncPreviewTicketDisposition::none: ticket="none";break;
        case AsyncPreviewTicketDisposition::pending: ticket="pending";break;
        case AsyncPreviewTicketDisposition::rejected: ticket="rejected";break;
        case AsyncPreviewTicketDisposition::drained: ticket="drained";break;
        default:return {};
        }
        switch(diagnostic.worker){
        case SdkAsyncWorkerDisposition::pending: worker="pending";break;
        case SdkAsyncWorkerDisposition::released: worker="released";break;
        case SdkAsyncWorkerDisposition::uncertain: worker="uncertain";break;
        default:return {};
        }
        if(diagnostic.worker==SdkAsyncWorkerDisposition::pending&&diagnostic.minimum_untouched_stack_bytes)return {};
        SdkAsyncTerminalReport report;
        if(!report.append("THERMION_PREVIEW_TERMINAL ticket=")||!report.append(ticket)||
           !report.append(" worker=")||!report.append(worker)||
           !report.append(" min_untouched_stack_bytes="))return {};
        if(!diagnostic.minimum_untouched_stack_bytes){
            if(!report.append("unavailable"))return {};
        }else{
            auto* first=report.bytes_.data()+report.size_;
            auto result=std::to_chars(first,report.bytes_.data()+report.bytes_.size(),
                *diagnostic.minimum_untouched_stack_bytes);
            if(result.ec!=std::errc{})return {};
            report.size_+=static_cast<std::size_t>(result.ptr-first);
        }
        return report;
    }
};
// Only a typed report from the explicit owner call reaches this sink.
// Existing stream errors or an incomplete flush are not publication.
[[nodiscard]] inline bool sdk_async_terminal_stdout(SdkAsyncTerminalReport const& report) noexcept {
    const auto text=report.text();
    return !text.empty()&&!std::ferror(stdout)&&
        std::fwrite(text.data(),1,text.size(),stdout)==text.size()&&
        std::fputc('\n',stdout)!=EOF&&std::fflush(stdout)==0&&!std::ferror(stdout);
}
}
