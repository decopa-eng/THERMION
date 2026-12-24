// Original mixed-language linkage witness; never execute mismatched objects.
using u8=unsigned char;
using u32=unsigned int;
using u64=unsigned long long;
typedef enum { mode_a=1, mode_b=2 } Mode;
typedef struct { u8 tag; Mode mode; bool valid; u64 stamp; u32 count; } Sample;
extern "C" u64 read_stamp(const Sample*);
extern "C" u32 read_valid(const Sample*);
extern "C" __attribute__((used,section(".research.caller"))) const Sample caller_sample={0x12,mode_b,1,0x0123456789abcdefULL,0x3456789a};
extern "C" __attribute__((used,noinline)) u64 caller_root() {
    return read_stamp(&caller_sample)+read_valid(&caller_sample);
}
