// Original scalar comparison witnesses. No device or control interfaces.
using s32=int; using u32=unsigned int; using s64=long long;
static_assert(sizeof(s32)==4 && sizeof(u32)==4 && sizeof(s64)==8);
#define API extern "C" __attribute__((used,noinline))
// Deliberate ordinary mixed-type comparison: warning is expected, not suppressed globally.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-compare"
API bool mixed_lt(s32 a,u32 b){return a<b;}
#pragma GCC diagnostic pop
API bool cast_lt(s32 a,u32 b){return static_cast<u32>(a)<b;}
API bool math_lt(s32 a,u32 b){return a<0 || static_cast<u32>(a)<b;}
API bool wide_lt(s32 a,u32 b){return static_cast<s64>(a)<static_cast<s64>(b);}
API bool nonnegative_lt(s32 a,u32 b){return a>=0 && static_cast<u32>(a)<b;}
API bool small_lt(signed char a,unsigned char b){return a<b;}
