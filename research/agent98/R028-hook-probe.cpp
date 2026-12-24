// Original host-only injected allocator failure and diagnostic recursion fixture.
#include <array>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
struct Result {
    unsigned roots{}, calls{}, nested{}, suppressed{}, saved{}, dropped{}, ceiling{}, maxdepth{};
};
struct Fixture {
    unsigned budget, capacity, policy;
    Result r;
    bool inside=false;
    std::array<unsigned,4> records{};
    void failure(unsigned id, unsigned depth) {
        ++r.calls;
        if (depth>r.maxdepth) r.maxdepth=depth;
        if(depth>1) ++r.nested;
        // Deliberate fixture-only ceiling. Not a product recursion limit.
        if(depth==8){++r.ceiling; return;}
        if(policy==1 && inside){++r.suppressed;return;}
        const bool old=inside;inside=true;
        bool captured=policy==2;
        if(policy!=2){
            if(budget){--budget;captured=true;}
            else failure(id,depth+1); // injected diagnostic allocation failure
        }
        if(captured && r.saved<capacity) records[r.saved++]=id;
        else if(depth==1) ++r.dropped;
        inside=old;
    }
    Result run(unsigned roots){
        for(unsigned i=1;i<=roots;++i){++r.roots;failure(i,1);}
        for(unsigned i=0;i<r.saved;++i)if(records[i]!=i+1)std::abort();
        if(r.saved+r.dropped!=roots || r.calls!=r.roots+r.nested)std::abort();
        return r;
    }
};
int main(){
    for(unsigned p=0;p<3;++p){
        unsigned cases=0,root_total=0,saved=0,dropped=0,calls=0,nested=0,suppressed=0,ceiling=0,maxdepth=0;
        for(unsigned n=1;n<=8;++n)for(unsigned b=0;b<=4;++b)for(unsigned c=0;c<=4;++c){
            Fixture f{b,c,p,{},false,{}};auto r=f.run(n);
            unsigned cap=c<n?c:n;unsigned alloc=b<n?b:n;
            unsigned expected=p==2?cap:(alloc<cap?alloc:cap);
            if(r.saved!=expected || r.nested!=(p==0?7*(n-alloc):p==1?n-alloc:0) || r.ceiling!=(p==0?n-alloc:0) || r.suppressed!=(p==1?n-alloc:0))return 1;
            ++cases;root_total+=r.roots;saved+=r.saved;dropped+=r.dropped;calls+=r.calls;nested+=r.nested;suppressed+=r.suppressed;ceiling+=r.ceiling;if(r.maxdepth>maxdepth)maxdepth=r.maxdepth;
        }
        std::printf("%u %u %u %u %u %u %u %u %u %u\n",p,cases,root_total,saved,dropped,calls,nested,suppressed,ceiling,maxdepth);
    }
}
