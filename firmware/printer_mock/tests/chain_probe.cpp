// Host test harness only; command arguments are not authenticated evidence.
#include "moonraker_mapping.hpp"
#include <charconv>
#include <cstdio>
#include <string_view>
#include <type_traits>

using namespace thm::printer_mock;
namespace {
Session session(std::uint64_t generation){return {generation,11,12,13,14};}
template<class T> bool parse(std::string_view s,T& v){
    if(s.empty())return false;
    auto const end=s.data()+s.size();
    auto const result=std::from_chars(s.data(),end,v);
    return result.ec==std::errc{}&&result.ptr==end;
}
template<class T> bool sample(char** args,std::uint64_t seq,std::optional<Sample<T>>& out){
    std::uint64_t tick{};
    if(!parse(args[0],tick))return false;
    std::string_view const kind(args[1]),data(args[2]);
    if(kind=="omitted")return tick==0&&data=="-";
    if(kind=="null"||kind=="invalid"){
        if(data!="-")return false;
        out=Sample<T>{seq,tick,kind=="null"?InputKind::null_value:InputKind::invalid,{}};
        return true;
    }
    if(kind!="value")return false;
    T v{};
    if constexpr(std::is_same_v<T,std::string_view>)v=data;
    else if(!parse(data,v))return false;
    out=Sample<T>{seq,tick,InputKind::value,v};
    return true;
}
void field(FieldView<Job> const& v){
    std::printf("{\"state\":%u,\"value\":",static_cast<unsigned>(v.state));
    if(v.value)std::printf("%u",static_cast<unsigned>(*v.value));else std::printf("null");
    std::printf(",\"tick\":");
    if(v.observed_at)std::printf("%llu",static_cast<unsigned long long>(*v.observed_at));else std::printf("null");
    std::printf("}");
}
void field(FieldView<std::int32_t> const& v){
    std::printf("{\"state\":%u,\"value\":",static_cast<unsigned>(v.state));
    if(v.value)std::printf("%lld",static_cast<long long>(*v.value));else std::printf("null");
    std::printf(",\"tick\":");
    if(v.observed_at)std::printf("%llu",static_cast<unsigned long long>(*v.observed_at));else std::printf("null");
    std::printf("}");
}
}
int main(int argc,char** argv){
    Observer o;
    for(int i=1;i<argc;){
        std::string_view const op(argv[i++]);
        if(op=="begin"){
            std::uint64_t gen{},now{};
            if(argc-i<2||!parse(argv[i],gen)||!parse(argv[i+1],now))return 1;
            i+=2;
            if(!o.begin({session(gen),Evidence::verified,Evidence::verified,{true,true},5,8},now))return 2;
        }else if(op=="apply"){
            std::uint64_t gen{},seq{},now{};
            if(argc-i<9||!parse(argv[i],gen)||!parse(argv[i+1],seq)||!parse(argv[i+2],now))return 1;
            MoonrakerPatch p{};p.temperature_sensor=21;
            if(!sample(argv+i+3,seq,p.print_stats_state)||!sample(argv+i+6,seq,p.temperature_celsius))return 1;
            i+=9;
            auto const r=o.apply(session(gen),map_moonraker(p,21),now);
            std::printf("{\"apply\":[%u,%u],\"authority\":false}\n",static_cast<unsigned>(r.job),static_cast<unsigned>(r.chamber_temperature));
        }else if(op=="retire")o.retire();
        else if(op=="view"){
            std::uint64_t now{};
            if(argc-i<1||!parse(argv[i++],now))return 1;
            auto const v=o.observe(now);
            std::printf("{\"session\":");
            if(v.session)std::printf("%llu",static_cast<unsigned long long>(v.session->generation));else std::printf("null");
            std::printf(",\"job\":");field(v.job);
            std::printf(",\"temperature\":");field(v.chamber_millicelsius);
            std::printf(",\"authority\":false}\n");
        }else return 1;
    }
    return 0;
}
