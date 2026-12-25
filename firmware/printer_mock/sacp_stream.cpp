#include "sacp_stream.hpp"
#include <algorithm>
#include <limits>

namespace thm::printer_mock {
void SacpStream::clear_frame() noexcept {
    std::fill_n(bytes_.begin(),used_,std::uint8_t{0});
    used_=0;expected_=0;deadline_=0;
}
void SacpStream::retire() noexcept {clear_frame();session_.reset();timeout_=0;}
bool SacpStream::advance(std::uint64_t now) noexcept {
    if(has_time_&&now<last_now_){retire();return false;}
    last_now_=now;has_time_=true;
    if(used_&&now>=deadline_){retire();return false;}
    return true;
}
bool SacpStream::begin(Session const& s,std::uint64_t now,std::uint64_t timeout) noexcept {
    if(session_||!s.generation||s.generation<=generation_floor_||!s.provider||
       !s.peer||!s.model||!s.firmware||!timeout)return false;
    if(!advance(now))return false;
    session_=s;generation_floor_=s.generation;timeout_=timeout;return true;
}
StreamState SacpStream::poll(Session const& s,std::uint64_t now) noexcept {
    if(!session_||s!=*session_)return StreamState::ignored;
    if(!advance(now))return StreamState::retired;
    return ready()?StreamState::ready:StreamState::waiting;
}
StreamFeed SacpStream::feed(Session const& s,std::span<std::uint8_t const> data,
                           std::uint64_t now) noexcept {
    auto const state=poll(s,now);
    if(state!=StreamState::waiting||data.empty())return {state,0};
    if(!used_){
        if(timeout_>std::numeric_limits<std::uint64_t>::max()-now){
            retire();return {StreamState::retired,0};
        }
        deadline_=now+timeout_;
    }
    std::size_t consumed=0;
    if(used_<7){
        auto const n=std::min(7U-used_,data.size());
        std::copy_n(data.begin(),n,bytes_.data()+used_);
        used_+=n;consumed+=n;
        if(used_<7)return {StreamState::waiting,consumed};
        auto const prefix=inspect_sacp_prefix(std::span(bytes_).first(7));
        if(prefix.status!=SacpFrameStatus::decoded){
            retire();return {StreamState::retired,consumed};
        }
        expected_=prefix.frame_bytes;
    }
    auto const n=std::min(expected_-used_,data.size()-consumed);
    std::copy_n(data.data()+consumed,n,bytes_.data()+used_);
    used_+=n;consumed+=n;
    if(!ready())return {StreamState::waiting,consumed};
    if(inspect_sacp(std::span(bytes_).first(used_)).status!=SacpFrameStatus::decoded){
        retire();return {StreamState::retired,consumed};
    }
    return {StreamState::ready,consumed};
}
std::optional<std::size_t> SacpStream::take(Session const& s,std::span<std::uint8_t> out,
                                           std::uint64_t now) noexcept {
    if(poll(s,now)!=StreamState::ready||out.size()<used_)return {};
    auto const n=used_;
    std::copy_n(bytes_.begin(),n,out.begin());
    clear_frame();
    return n;
}
}
