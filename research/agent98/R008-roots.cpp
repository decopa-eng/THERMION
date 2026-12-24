using U = unsigned;
#define SEC(n) __attribute__((section(n),noinline,used))
extern "C" U internal(U);
extern "C" U external(U);
extern "C" U unresolved(U);
extern "C" const U flash_table[4];
extern "C" U (*const callback_slot)(U);
extern "C" SEC(".research.root.clean") U root_clean(U x){return internal(x)+1;}
extern "C" SEC(".research.root.direct") U root_direct(U x){return external(x)+1;}
extern "C" SEC(".research.root.data") U root_data(U x){return flash_table[x&3];}
extern "C" SEC(".research.root.indirect") U root_indirect(U x){return callback_slot(x)+1;}
extern "C" SEC(".research.root.unknown") U root_unknown(U x){return unresolved(x)+1;}
extern "C" SEC(".research.root.param") U root_param(U (*p)(U), U x){return p(x)+1;}
