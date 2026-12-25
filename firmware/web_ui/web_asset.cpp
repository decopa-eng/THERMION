#include "web_asset.hpp"
#include "web_asset_data.hpp"
namespace thm {
namespace {
constexpr std::size_t max_header=256,max_tokens=16,max_chunk=512;
constexpr bool ws(char c) noexcept{return c==' '||c=='\t';}
std::string_view trim(std::string_view v) noexcept{
    while(!v.empty()&&ws(v.front()))v.remove_prefix(1);
    while(!v.empty()&&ws(v.back()))v.remove_suffix(1);
    return v;
}
// All callers prove range bounds before constructing views. Avoid checked
// substr() and its out-of-range exception machinery in this small parser.
std::size_t delimiter(std::string_view v,char c) noexcept{
    std::size_t i=0;
    while(i<v.size()&&v[i]!=c)++i;
    return i;
}
constexpr char lower(char c) noexcept{return c>='A'&&c<='Z'?static_cast<char>(c+('a'-'A')):c;}
bool eq(std::string_view a,std::string_view b) noexcept{
    if(a.size()!=b.size())return false;
    for(std::size_t i=0;i<a.size();++i)if(lower(a[i])!=b[i])return false;
    return true;
}
bool token(std::string_view v) noexcept{
    if(v.empty())return false;
    for(char c:v){
        if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9'))continue;
        switch(c){
        case '!':case '#':case '$':case '%':case '&':case '\'':case '*':
        case '+':case '-':case '.':case '^':case '_':case '`':case '|':case '~':break;
        default:return false;
        }
    }
    return true;
}
// Only zero versus positive quality matters for the sole representation.
// Preserve the strict grammar (including at most three decimal digits).
enum class Quality : std::uint8_t { invalid,zero,positive };
Quality quality(std::string_view v) noexcept{
    if(v.empty()||(v.front()!='0'&&v.front()!='1'))return Quality::invalid;
    bool const one=v.front()=='1';
    bool positive=one;
    if(v.size()>1){
        if(v[1]!='.'||v.size()>5)return Quality::invalid;
        for(std::size_t i=2;i<v.size();++i){
            char const c=v[i];
            if(c<'0'||c>'9'||(one&&c!='0'))return Quality::invalid;
            positive=positive||c!='0';
        }
    }
    return positive?Quality::positive:Quality::zero;
}
constexpr WebAssetResponse representation{WebAssetStatus::available,web_asset::gzip,
    "text/html; charset=utf-8","gzip","no-store","Accept-Encoding"};
}
WebAssetResponse const& web_asset_representation() noexcept{return representation;}
WebAssetStatus select_web_asset_status(bool present,std::string_view field) noexcept{
    if(field.size()>max_header)return WebAssetStatus::invalid;
    if(!present)return field.empty()?WebAssetStatus::available:WebAssetStatus::invalid;
    field=trim(field);
    if(field.empty())return WebAssetStatus::not_acceptable;
    // Three relevant codings: track occurrence independently of quality.
    constexpr unsigned gzip=1U,wild=2U,identity=4U;
    unsigned seen=0,positive=0;
    std::size_t count=0;
    while(true){
        if(++count>max_tokens)return WebAssetStatus::invalid;
        auto const comma=delimiter(field,',');
        auto const item=trim({field.data(),comma});
        auto const semicolon=delimiter(item,';');
        auto const coding=trim({item.data(),semicolon});
        if(!token(coding))return WebAssetStatus::invalid;
        auto q=Quality::positive;
        if(semicolon<item.size()){
            auto param=trim({item.data()+semicolon+1,item.size()-semicolon-1});
            if(param.size()<2||lower(param[0])!='q'||param[1]!='=')return WebAssetStatus::invalid;
            param.remove_prefix(2);
            q=quality(param);if(q==Quality::invalid)return WebAssetStatus::invalid;
        }
        unsigned const bit=eq(coding,"gzip")?gzip:eq(coding,"*")?wild:eq(coding,"identity")?identity:0U;
        if((seen&bit)!=0)return WebAssetStatus::invalid;
        seen|=bit;
        if(q==Quality::positive)positive|=bit;
        if(comma==field.size())break;
        field.remove_prefix(comma+1);
    }
    if((positive&((seen&gzip)!=0?gzip:wild))!=0)return WebAssetStatus::available;
    return WebAssetStatus::not_acceptable;
}
WebAssetResponse select_web_asset(bool present,std::string_view field) noexcept{
    auto const status=select_web_asset_status(present,field);
    return status==WebAssetStatus::available?representation:WebAssetResponse{status};
}
std::span<std::uint8_t const> web_asset_chunk(WebAssetResponse const& r,std::size_t offset,std::size_t requested) noexcept{
    // Accept only exact owned representation, not an arbitrary borrowed span.
    if(r.status!=WebAssetStatus::available||r.body.data()!=web_asset::gzip.data()||
       r.body.size()!=web_asset::gzip.size()||offset>=r.body.size()||!requested)return {};
    auto n=r.body.size()-offset;
    if(n>requested)n=requested;
    if(n>max_chunk)n=max_chunk;
    return {r.body.data()+offset,n};
}
}
