#include "board_resource_model.hpp"
#include <array>
#include <cstdio>
using namespace thm::offline_board;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label) {
    ++checks;
    if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}
}
constexpr Identity silicon_a{Space::silicon,101},contact_a{Space::contact,101},net_a{Space::net,301};
constexpr Identity silicon_b{Space::silicon,102},net_c{Space::net,101},reserved_d{Space::contact,104};
constexpr std::array resources{
    Resource{1,3,0,7},Resource{2,7,0,7},Resource{3,1,0,0},Resource{4,4,7,0}
};
constexpr std::array aliases{
    Alias{silicon_a,1},Alias{contact_a,1},Alias{net_a,1},
    Alias{silicon_b,2},Alias{net_c,3},Alias{reserved_d,4}
};
constexpr auto good=Result::consistent_fixture;
constexpr Claim claim(Identity i,unsigned owner=1,Capability c=Capability::input,Mask p=8) noexcept {
    return {i,owner,c,p};
}
template<std::size_t N> constexpr Result run(std::array<Claim,N> const& c) noexcept {
    return validate(resources,aliases,c);
}
static_assert(run(std::array{claim(silicon_a)})==good);
static_assert(run(std::array{claim(silicon_a),claim(contact_a,2)})==Result::conflict);
}
int main(){
    check(run(std::array<Claim,0>{})==good,"empty claim set structural only");
    check(run(std::array{claim(silicon_a),claim(net_c)})==good,"equal tokens in different namespaces are not aliases");
    check(run(std::array{claim(net_a),claim(contact_a)})==Result::conflict,"alias duplicate same owner");
    check(run(std::array{claim(silicon_a),claim(silicon_b,2)})==Result::conflict,"mutually exclusive resources");
    check(run(std::array{claim({Space::contact,102})})==Result::unavailable,"wrong namespace");
    check(run(std::array{claim(net_c,1,Capability::indicator)})==Result::unavailable,"unsupported capability");
    check(run(std::array{claim({Space::net,999})})==Result::unavailable,"unknown resource");
    check(run(std::array{claim(reserved_d,1,Capability::console,8)})==good,"unreserved application phase structural only");
    for(unsigned m=1;m<=15;++m){
        auto const mask=static_cast<Mask>(m);
        check(run(std::array{claim(reserved_d,1,Capability::console,mask)})==((m&7U)!=0?Result::reserved:good),"reserved lifecycle mask");
        for(unsigned n=1;n<=15;++n){
            auto const other=static_cast<Mask>(n);
            auto const expected=(m&n)!=0?Result::conflict:good;
            check(run(std::array{claim(silicon_a,1,Capability::input,mask),claim(contact_a,2,Capability::input,other)})==expected,"alias lifecycle overlap");
            check(run(std::array{claim(silicon_a,1,Capability::input,mask),claim(silicon_b,2,Capability::console,other)})==expected,"exclusive lifecycle overlap");
            check(run(std::array{claim(net_c,1,Capability::input,mask),claim(silicon_a,1,Capability::input,other)})==good,"distinct resource lifecycle");
            check(run(std::array{claim(contact_a,2,Capability::input,other),claim(silicon_a,1,Capability::input,mask)})==expected,"alias order independence");
            check(run(std::array{claim(silicon_b,2,Capability::console,other),claim(silicon_a,1,Capability::input,mask)})==expected,"exclusive order independence");
            check(run(std::array{claim(net_a,3,Capability::indicator,other),claim(silicon_a,1,Capability::input,mask)})==expected,"net role alias across capability");
        }
    }
    for(auto c:{claim(silicon_a,0),claim({static_cast<Space>(255),101}),claim({Space::silicon,0}),claim(silicon_a,1,static_cast<Capability>(3)),claim(silicon_a,1,static_cast<Capability>(0)),claim(silicon_a,1,Capability::input,0),claim(silicon_a,1,Capability::input,16)})
        check(run(std::array{c})==Result::invalid_claim,"invalid claim shape");
    auto rr=resources;rr[1].canonical=1;
    check(validate(rr,aliases,{})==Result::invalid_descriptor,"duplicate resource");
    rr=resources;rr[0].capabilities=0;
    check(validate(rr,aliases,{})==Result::invalid_descriptor,"empty capabilities");
    rr=resources;rr[0].reserved=16;
    check(validate(rr,aliases,{})==Result::invalid_descriptor,"invalid reservation");
    rr=resources;rr[0].canonical=99;
    check(validate(rr,aliases,{})==Result::invalid_descriptor,"orphan resource");
    auto aa=aliases;aa[1].identity=aa[0].identity;
    check(validate(resources,aa,{})==Result::invalid_descriptor,"duplicate alias");
    aa=aliases;aa[1].canonical=99;
    check(validate(resources,aa,{})==Result::invalid_descriptor,"dangling alias");
    aa=aliases;aa[1].identity.space=static_cast<Space>(255);
    check(validate(resources,aa,{})==Result::invalid_descriptor,"unknown alias namespace");
    check(validate({},aliases,{})==Result::invalid_descriptor,"empty resources");
    check(validate(resources,{},{} )==Result::invalid_descriptor,"empty aliases");
    rr=resources;rr[0].capabilities=8;
    check(validate(rr,aliases,{})==Result::invalid_descriptor,"unknown capability bit");
    rr=resources;rr[0].canonical=0;
    check(validate(rr,aliases,{})==Result::invalid_descriptor,"zero canonical identity");
    aa=aliases;aa[0].identity.token=0;
    check(validate(resources,aa,{})==Result::invalid_descriptor,"zero alias identity");
    aa=aliases;aa[0].canonical=0;
    check(validate(resources,aa,{})==Result::invalid_descriptor,"zero alias target");
    auto const before=resources;
    (void)run(std::array{claim(silicon_a),claim(contact_a,2)});
    check(resources[0].canonical==before[0].canonical&&resources[0].reserved==before[0].reserved,"validation has no resource mutation");
    std::printf("THERMION_BOARD_RESOURCE_MODEL %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
