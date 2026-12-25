#include "web_wire.hpp"
#include <array>
#include <cstdio>
#include <string>
using namespace thm;
int main(){
    unsigned checks=0,failed=0;
    auto check=[&](bool ok,char const* label){++checks;if(!ok){++failed;std::printf("FAIL %s\n",label);}};
    using A=WebAdmission;using M=WebMethod;using R=WebRoute;
    struct Case{WebPreviewRequest request;unsigned code;char const* phrase;};
    constexpr auto yes=A::admitted;
    Case const cases[]={
        {{yes,M::get,R::preview,true,"gzip"},200,"OK"},
        {{yes,M::head,R::preview,true,"gzip"},200,"OK"},
        {{yes,M::get,R::preview,true,"gzip;q=2"},400,"Bad Request"},
        {{A::denied,M::get,R::preview,true,"gzip"},403,"Forbidden"},
        {{yes,M::get,R::missing,true,"gzip"},404,"Not Found"},
        {{yes,M::unsupported,R::preview,true,"gzip"},405,"Method Not Allowed"},
        {{yes,M::get,R::preview,true,"br"},406,"Not Acceptable"}
    };
    std::string get_header;
    for(auto const& c:cases){
        auto const p=plan_web_preview(c.request);
        std::string expected="HTTP/1.1 "+std::to_string(c.code)+" "+c.phrase+"\r\nContent-Length: "+
            std::to_string(c.code==200?web_asset_representation().body.size():0U)+"\r\n";
        if(c.code==200)expected+="Content-Type: text/html; charset=utf-8\r\nContent-Encoding: gzip\r\n";
        expected+="Cache-Control: no-store\r\n";
        if(c.code==200||c.code==406)expected+="Vary: Accept-Encoding\r\n";
        if(c.code==405)expected+="Allow: GET, HEAD\r\n";
        expected+="Connection: close\r\n\r\n";
        std::array<char,web_wire_header_limit+1> buffer{};
        for(std::size_t cap=0;cap<=buffer.size();++cap){
            buffer.fill('!');
            auto n=write_web_preview_header(p,{buffer.data(),cap});
            bool const fits=cap>=expected.size();
            check(n==(fits?expected.size():0U),"exact length");
            if(fits)check(std::string_view(buffer.data(),n)==expected,"exact wire bytes");
            bool unchanged=true;
            for(std::size_t i=fits?expected.size():0U;i<buffer.size();++i)
                unchanged=unchanged&&buffer[i]=='!';
            check(unchanged,"no partial output or tail write");
        }
        check(expected.size()<=web_wire_header_limit,"bounded fixture");
        std::array<char,web_wire_scratch_capacity> compact{};
        compact.fill('!');
        auto const compact_n=write_web_preview_header(p,compact);
        check(compact_n==expected.size(),"compact scratch length");
        check(std::string_view(compact.data(),compact_n)==expected,"compact scratch wire parity");
        bool compact_tail=true;
        for(std::size_t i=compact_n;i<compact.size();++i)compact_tail=compact_tail&&compact[i]=='!';
        check(compact_tail,"compact scratch tail");
        std::array<char,web_wire_provider_capacity> provider{};
        provider.fill('!');
        auto const provider_n=write_web_preview_header(p,provider);
        check(provider_n==expected.size(),"provider scratch length");
        check(provider_n<=provider.size()&&
              std::string_view(provider.data(),provider_n)==expected,"provider scratch wire parity");
        bool provider_tail=provider_n<=provider.size();
        for(std::size_t i=provider_n;i<provider.size();++i)provider_tail=provider_tail&&provider[i]=='!';
        check(provider_tail,"provider scratch tail");
        check(write_web_preview_header(p,{})==0,"null empty span");
        // Nonzero subspan offsets: writes must stay within the supplied view.
        for(std::size_t offset:{1U,7U,31U}){
            std::array<char,web_wire_header_limit+32> guarded{};
            for(bool short_buffer:{false,true}){
                guarded.fill('!');
                auto cap=expected.size()-(short_buffer?1U:0U);
                auto n=write_web_preview_header(p,{guarded.data()+offset,cap});
                check(n==(short_buffer?0U:expected.size()),"subspan exact length");
                if(!short_buffer)
                    check(std::string_view(guarded.data()+offset,n)==expected,"subspan exact bytes");
                bool intact=true;
                for(std::size_t i=0;i<guarded.size();++i){
                    if(short_buffer||i<offset||i>=offset+n)intact=intact&&guarded[i]=='!';
                }
                check(intact,"subspan guard bytes");
            }
        }
        if(c.request.method==M::get&&c.code==200)get_header=expected;
        if(c.request.method==M::head)check(expected==get_header&&!p.send_body(),"HEAD metadata parity");
    }
    std::printf("THERMION_WEB_WIRE_CHECKS %u/%u\n",checks-failed,checks);
    return failed?1:0;
}
