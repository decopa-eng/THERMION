// Original nondeployable numeric predicate fixture; no SDK or device calls.
using u32 = unsigned int;
static_assert(sizeof(float)==4 && sizeof(u32)==4);
static_assert(__FLT_RADIX__==2 && __FLT_MANT_DIG__==24 && __FLT_MAX_EXP__==128);
#define PROBE extern "C" __attribute__((noinline,used))
PROBE bool finite_check(float x) { return __builtin_isfinite(x); }
PROBE bool outside_negated(float x) { return !(x < -1.0f || x > 1.0f); }
PROBE bool ordered_interval(float x) { return x >= -1.0f && x <= 1.0f; }
PROBE bool combined_check(float x) { return __builtin_isfinite(x) && !(x < -1.0f || x > 1.0f); }
PROBE bool raw_finite(u32 bits) { return (bits & 0x7f800000u) != 0x7f800000u; }
PROBE bool raw_interval(u32 bits) { return (bits & 0x7fffffffu) <= 0x3f800000u; }
PROBE bool bitcast_finite(float x) { return raw_finite(__builtin_bit_cast(u32,x)); }
PROBE bool widened_i32(float x) { return static_cast<double>(x)>=-2147483648.0 && static_cast<double>(x)<2147483648.0; }
