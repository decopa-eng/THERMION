using U=unsigned;
#define SEC(n) __attribute__((section(n),noinline,used))
extern "C" SEC(".research.internal.code") U internal(U x){return x+7;}
extern "C" SEC(".research.external.code") U external(U x){return x^123;}
extern "C" __attribute__((section(".research.external.data"),used)) const U flash_table[4]={3,7,11,19};
extern "C" __attribute__((section(".research.internal.ptr"),used)) U (*const callback_slot)(U)=external;
