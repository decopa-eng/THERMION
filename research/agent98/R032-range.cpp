// Original arithmetic witnesses; no pointer access, parser or device operation.
using u8=unsigned char; using u32=unsigned int; using u64=unsigned long long;
static_assert(sizeof(u8)==1 && sizeof(u32)==4 && sizeof(u64)==8);
#define API extern "C" __attribute__((noinline,used))
API bool narrow8(u8 a,u8 b,u8 cap){return static_cast<u8>(a+b)<=cap;}
API bool promoted8(u8 a,u8 b,u8 cap){return a+b<=cap;}
API bool wrapped32(u32 a,u32 b,u32 cap){return a+b<=cap;}
API bool subtract32(u32 a,u32 b,u32 cap){return a<=cap && b<=cap-a;}
API bool wide32(u32 a,u32 b,u32 cap){return static_cast<u64>(a)+b<=cap;}
API bool builtin32(u32 a,u32 b,u32 cap){u32 sum;return !__builtin_add_overflow(a,b,&sum)&&sum<=cap;}
