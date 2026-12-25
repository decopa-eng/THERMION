#include "web_response.hpp"
#include <array>
#include <cstdio>
#include <limits>
using namespace thm;
int main(){
    unsigned checks=0,failures=0;
    auto check=[&](bool ok,char const* label){++checks;if(!ok){++failures;std::printf("FAIL %s\n",label);}};
    using A=WebAdmission;using M=WebMethod;using R=WebRoute;
    struct Encoding {bool present;std::string_view value;unsigned status;};
    constexpr Encoding encodings[]={{false,"",200},{true,"gzip",200},{true,"",406},
        {true,"gzip;q=0",406},{true,"gzip;q=2",400},{false,"gzip",400}};
    constexpr A admissions[]={A::denied,A::admitted,static_cast<A>(255)};
    constexpr M methods[]={M::invalid,M::get,M::head,M::unsupported,static_cast<M>(255)};
    constexpr R routes[]={R::invalid,R::missing,R::preview,static_cast<R>(255)};
    auto const original=select_web_asset(false,"");
    auto const& shared=web_asset_representation();
    check(shared.status==WebAssetStatus::available&&shared.body.data()==original.body.data()&&shared.body.size()==original.body.size(),"shared immutable representation");
    for(auto e:encodings){
        auto const legacy=select_web_asset(e.present,e.value);
        auto const status=select_web_asset_status(e.present,e.value);
        check(status==legacy.status,"status-only parity");
        check(status==WebAssetStatus::available?legacy.body.data()==shared.body.data():legacy.body.empty(),"status-only body disposition");
    }
    auto copy=original;copy.body={};
    check(copy.body.empty()&&!shared.body.empty(),"legacy value mutation isolated");
    for(auto a:admissions)for(auto m:methods)for(auto r:routes)for(auto e:encodings){
        auto p=plan_web_preview({a,m,r,e.present,e.value});
        unsigned expected=e.status;
        if(a!=A::admitted)expected=403;
        else if(m!=M::get&&m!=M::head&&m!=M::unsupported)expected=400;
        else if(r==R::missing)expected=404;
        else if(r!=R::preview)expected=400;
        else if(m==M::unsupported)expected=405;
        bool success=expected==200,body=success&&m==M::get;
        check(p.status()==expected,"status");
        check(p.send_body()==body,"body permission");
        check(p.content_length()==(success?original.body.size():0U),"representation length");
        check(p.content_type()==(success?original.content_type:std::string_view{}),"content type");
        check(p.content_encoding()==(success?original.content_encoding:std::string_view{}),"content encoding");
        check(p.cache_control()=="no-store","cache policy");
        check(p.vary()==((success||expected==406)?"Accept-Encoding":""),"vary");
        check(p.allow()==(expected==405?"GET, HEAD":""),"allow");
        auto c=p.chunk(0,512);
        check(body?(!c.empty()&&c.data()==original.body.data()):c.empty(),"first chunk");
        check(p.chunk(0,0).empty()&&p.chunk(std::numeric_limits<std::size_t>::max(),1).empty(),"invalid range");
    }
    auto p=plan_web_preview({A::admitted,M::get,R::preview,true,"gzip"});
    std::size_t offset=0;
    while(offset<p.content_length()){
        auto c=p.chunk(offset,73);
        check(!c.empty()&&c.size()<=73&&c.data()==original.body.data()+offset,"partial range");
        if(c.empty())break;
        offset+=c.size();
    }
    check(offset==p.content_length()&&p.chunk(offset,1).empty(),"complete representation");
    auto denied=plan_web_preview({});
    check(denied.status()==403&&denied.chunk(0,512).empty(),"default denied");
    std::printf("THERMION_WEB_RESPONSE_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
