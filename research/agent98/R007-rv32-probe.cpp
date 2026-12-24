using u32 = unsigned int;
using u64 = unsigned long long;
#define CODE __attribute__((section(".research_code"), noinline))
extern "C" u32 seed();
extern "C" CODE u32 direct(u32 a,u32 b){ return a/b; }
extern "C" CODE u64 wide_div(u64 a,u64 b){ return a/b; }
extern "C" CODE u32 dynamic_local(){ static u32 v=seed(); return v; }
extern "C" CODE u32 constant_local(){ static constinit u32 v=17; return v; }
extern "C" CODE u32 atomic32(u32* p){return __atomic_fetch_add(p,1,__ATOMIC_SEQ_CST);}
extern "C" CODE u64 atomic64(u64* p){return __atomic_fetch_add(p,1,__ATOMIC_SEQ_CST);}
struct Base { virtual u32 read() const=0; };
struct Derived final : Base { u32 read() const override {return 42;} };
extern "C" CODE u32 indirect(const Base* p){return p->read();}
extern "C" CODE const Base* instance(){ static Derived d; return &d; }
static const u32 table[8]={2,3,5,7,11,13,17,19};
extern "C" CODE u32 lookup(u32 i){return table[i&7];}
extern "C" CODE u32* tls(){static thread_local u32 v=0; return &v;}
