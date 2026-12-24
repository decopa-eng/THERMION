// Original host-only ownership fixture. Injected refusal, real small allocations.
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
struct Ledger {
    unsigned fail, attempts=0, acquired=0, released=0, complete=0;
    std::array<unsigned,4> order{};
    void* take() {
        if(++attempts==fail) return nullptr;
        void* p=std::malloc(16);
        if(!p) std::abort(); // unexpected host OOM, not the injected condition
        ++acquired; return p;
    }
    void drop(void* p,unsigned id) {
        if(!p || released>=order.size()) std::abort();
        order[released++]=id; std::free(p);
    }
};
struct Owner {
    Ledger& l; unsigned id; void* p=nullptr;
    Owner(Ledger& a,unsigned i):l(a),id(i){}
    Owner(const Owner&)=delete; Owner& operator=(const Owner&)=delete;
    bool acquire(){if(p) std::abort(); p=l.take(); return p!=nullptr;}
    ~Owner(){if(p)l.drop(p,id);}
};
struct Session {
    Ledger& l; Owner a,b,c,d;
    explicit Session(Ledger& x):l(x),a(x,1),b(x,2),c(x,3),d(x,4){}
    bool init(){return a.acquire()&&b.acquire()&&c.acquire()&&d.acquire()&&l.fail!=5;}
    ~Session(){++l.complete;}
};
#if defined(__cpp_exceptions)
struct Refused{};
struct ThrowOwner:Owner {
    ThrowOwner(Ledger& l,unsigned id):Owner(l,id){if(!acquire())throw Refused{};}
};
struct ThrowSession {
    Ledger& l; ThrowOwner a,b,c,d;
    explicit ThrowSession(Ledger& x):l(x),a(x,1),b(x,2),c(x,3),d(x,4){if(l.fail==5)throw Refused{};}
    ~ThrowSession(){++l.complete;}
};
#endif
bool explicit_init(Ledger& l){Session s(l);return s.init();}
#if defined(__cpp_exceptions)
bool throwing_init(Ledger& l){try{ThrowSession s(l);return true;}catch(const Refused&){return false;}}
#endif
void test(const char* name,bool(*f)(Ledger&),bool throwing){
    for(unsigned fail=0;fail<=5;++fail){
        Ledger l{fail}; bool ok=f(l);
        unsigned expected=(fail>=1&&fail<=4)?fail-1:4;
        if(ok!=(fail==0)||l.acquired!=expected||l.released!=expected||l.complete!=(throwing&&fail!=0?0u:1u))std::abort();
        for(unsigned i=0;i<l.released;++i)if(l.order[i]!=expected-i)std::abort();
        std::printf("%s %u %u %u %u %u ",name,fail,unsigned(ok),l.acquired,l.released,l.complete);
        for(unsigned i=0;i<l.released;++i)std::printf("%u",l.order[i]);
        std::puts("");
    }
}
struct Marker {~Marker(){std::puts("automatic-destructor");std::fflush(stdout);}};
void at_exit(){std::puts("atexit-handler");std::fflush(stdout);}
int main(int argc,char** argv){
    if(argc==2){
        if(std::atexit(at_exit)!=0)return 2;
        Marker m;std::puts("entered");std::fflush(stdout);
        if(std::strcmp(argv[1],"exit")==0)std::exit(7);
        if(std::strcmp(argv[1],"_Exit")==0)std::_Exit(7);
        if(std::strcmp(argv[1],"return")==0)return 7;
        return 2;
    }
    test("explicit",explicit_init,false);
#if defined(__cpp_exceptions)
    test("throw",throwing_init,true);
#endif
}
