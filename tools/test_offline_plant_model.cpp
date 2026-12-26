#include "offline_plant_model.hpp"
#include <array>
#include <cstdio>
#include <limits>
using namespace thm::offline_plant;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){
    ++checks;
    if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}
}
bool near(double a,double b,double tol=1e-12) noexcept {return std::abs(a-b)<=tol;}
// Independent RK4 integration of the differential equation, not the analytic expression.
double rk4(double x,double y,double k,double t) noexcept {
    constexpr unsigned steps=4096;
    double const h=t/static_cast<double>(steps);
    auto const f=[=](double v){return k*(y-v);};
    for(unsigned i=0;i<steps;++i){
        double const a=f(x),b=f(x+h*a/2),c=f(x+h*b/2),d=f(x+h*c);
        x+=h*(a+2*b+2*c+d)/6;
    }
    return x;
}
}
int main(){
    constexpr std::array states{0.0,0.25,0.5,0.75,1.0};
    constexpr std::array rates{0.01,0.25,1.0,2.0};
    constexpr std::array times{0.0,0.01,0.5,1.0,4.0};
    for(double x:states)for(double y:states)for(double k:rates)for(double t:times){
        auto const z=evolve(x,y,k,t);
        check(z&&*z>=std::min(x,y)&&*z<=std::max(x,y),"bounded passive relaxation");
        if(!z)continue;
        check(near(*z,rk4(x,y,k,t),2e-10),"independent numerical oracle");
        auto const half=evolve(x,y,k,t/2);
        auto const twice=half?evolve(*half,y,k,t/2):std::nullopt;
        check(twice&&near(*twice,*z),"semigroup constant-condition identity");
        auto const later=evolve(x,y,k,t+0.25);
        check(later&&std::abs(*later-y)<=std::abs(*z-y)+1e-15,"approach equilibrium");
        if(t==0.0||x==y)check(*z==x,"zero time or equilibrium identity");
    }
    for(double t:times){
        auto const bounds=envelope({0.2,0.8},{0.1,0.9},{0.1,2.0},t);
        check(bounds&&bounds->low<=bounds->high,"ordered range");
        if(!bounds)continue;
        for(unsigned i=0;i<=8;++i)for(unsigned j=0;j<=8;++j)for(unsigned k=0;k<=8;++k){
            auto const x=evolve(std::lerp(0.2,0.8,static_cast<double>(i)/8),
                std::lerp(0.1,0.9,static_cast<double>(j)/8),
                std::lerp(0.1,2.0,static_cast<double>(k)/8),t);
            check(x&&*x>=bounds->low-1e-14&&*x<=bounds->high+1e-14,"interior uncertainty sample");
        }
    }
    auto const point=envelope({0.2,0.2},{0.9,0.9},{0.3,0.3},1);
    auto const exact=evolve(0.2,0.9,0.3,1);
    check(point&&exact&&point->low==*exact&&point->high==*exact,"degenerate envelope");
    auto const tiny=evolve(0,1,1e-12,1e-6);
    check(tiny&&*tiny>0&&near(*tiny,1e-18,1e-30),"small relaxation retained");
    for(double z:{0.5,0.5000000000000001,20.0,40.0,41.0,100.0,700.0}){
        auto const cooling=evolve(1,0,1,z);
        double const expected=std::exp(-z);
        check(cooling&&*cooling>0&&near(*cooling/expected,1.0,2e-15),"late residual is not rounded away");
    }
    auto const tiny_elapsed=evolve(1,0,std::numeric_limits<double>::max(),std::numeric_limits<double>::min());
    check(tiny_elapsed&&near(*tiny_elapsed,std::exp(-std::numeric_limits<double>::max()*std::numeric_limits<double>::min())),"finite product across extreme scales");
    auto const huge=evolve(0,1,std::numeric_limits<double>::max(),std::numeric_limits<double>::max());
    check(huge&&*huge==1.0,"large relaxation without product overflow");
    auto const denorm=evolve(0,1,std::numeric_limits<double>::denorm_min(),1);
    check(denorm&&*denorm>=0.0&&*denorm<=1.0,"subnormal input bounded");
    double const nan=std::numeric_limits<double>::quiet_NaN(),inf=std::numeric_limits<double>::infinity();
    for(double bad:{nan,inf,-inf,-0.1,1.1}){
        check(!evolve(bad,0.5,1,1),"invalid initial");
        check(!evolve(0.5,bad,1,1),"invalid equilibrium");
    }
    for(double bad:{nan,inf,-inf,-1.0,0.0})check(!evolve(0,1,bad,1),"invalid rate");
    for(double bad:{nan,inf,-inf,-1.0})check(!evolve(0,1,1,bad),"invalid time");
    check(!envelope({0.8,0.2},{0,1},{1,2},1),"reversed initial range");
    check(!envelope({0,1},{0.8,0.2},{1,2},1),"reversed equilibrium range");
    check(!envelope({0,1},{0,1},{2,1},1),"reversed rate range");
    check(!envelope({0,1},{0,1},{0,1},1),"zero rate range");
    check(!envelope({0,nan},{0,1},{1,2},1),"nonfinite range");
    check(!envelope({0,1},{0,1},{1,2},inf),"nonfinite duration");
    std::printf("THERMION_OFFLINE_PLANT_MODEL %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
