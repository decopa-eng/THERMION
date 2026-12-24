#ifndef TAG
#error TAG required
#endif
#ifndef PRIORITY
#error PRIORITY required
#endif
#define JOIN_I(a,b) a##b
#define JOIN(a,b) JOIN_I(a,b)
extern "C" void research_observe(unsigned);
extern "C" __attribute__((constructor(PRIORITY),noinline)) void JOIN(init_,TAG)(){research_observe(PRIORITY);}
extern "C" __attribute__((used,noinline)) int JOIN(anchor_,TAG)(){return PRIORITY;}
extern "C" __attribute__((used,noinline)) int JOIN(unused_,TAG)(){return PRIORITY+1;}
