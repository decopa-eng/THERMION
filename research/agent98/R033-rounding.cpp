// Original scalar arithmetic witnesses. No control algorithm or hardware access.
using i32=int; using i64=long long;
static_assert(sizeof(i32)==4 && sizeof(i64)==8);
#define API extern "C" __attribute__((used,noinline))
// Domain: d > 0. The caller independently establishes this precondition.
API i32 trunc_q(i32 n,i32 d){return n/d;}
API i32 floor_q(i32 n,i32 d){i32 q=n/d,r=n%d;return q-(r<0);}
API i32 nearest_away_q(i32 n,i32 d){i32 q=n/d,r=n%d; i32 mag=r<0?-r:r;return q+(mag>=d-mag?(n<0?-1:1):0);}
API i32 nearest_even_q(i32 n,i32 d){i32 q=n/d,r=n%d; i32 mag=r<0?-r:r;return q+((mag>d-mag||(mag==d-mag&&q%2!=0))?(n<0?-1:1):0);}
