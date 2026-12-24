/* Original bilingual compile-only ABI fixture; no product schema. */
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;
#ifdef __cplusplus
typedef bool flag_t;
#define ALIGN(T) alignof(T)
#define ASSERT(X) static_assert(X)
#define EXTERN extern "C"
#else
typedef _Bool flag_t;
#define ALIGN(T) _Alignof(T)
#define ASSERT(X) _Static_assert(X, #X)
#define EXTERN
#endif
typedef enum { mode_a=1, mode_b=2 } Mode;
typedef struct { u8 tag; Mode mode; flag_t valid; u64 stamp; u32 count; } Sample;
ASSERT(sizeof(u8)==1 && sizeof(u32)==4 && sizeof(u64)==8);
#define OFF(F) __builtin_offsetof(Sample,F)
EXTERN __attribute__((used,section(".research.layout"))) const u32 layout[]={
 sizeof(Sample),ALIGN(Sample),sizeof(Mode),sizeof(flag_t),OFF(tag),OFF(mode),OFF(valid),OFF(stamp),OFF(count)
};
EXTERN __attribute__((used,section(".research.sample"))) const Sample sample={0x12,mode_b,1,0x0123456789abcdefULL,0x3456789a};
EXTERN __attribute__((noinline,used)) u64 read_stamp(const Sample* p){ return p->stamp; }
EXTERN __attribute__((noinline,used)) u32 read_valid(const Sample* p){ return p->valid; }
