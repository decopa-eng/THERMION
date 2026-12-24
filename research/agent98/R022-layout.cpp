// Original compile-only ABI witnesses; not a wire format or product schema.
using u8 = unsigned char;
using u16 = unsigned short;
using u32 = unsigned int;
using u64 = unsigned long long;
static_assert(sizeof(u8)==1 && sizeof(u16)==2 && sizeof(u32)==4 && sizeof(u64)==8);
enum Mode { mode_a=1, mode_b=2 };
struct Native { u8 tag; unsigned long count; Mode mode; bool valid; u64 stamp; u16 code; };
struct Fixed { u8 tag; u32 count; u8 mode; u8 valid; u64 stamp; u16 code; };
struct Reordered { u8 tag; u32 count; u8 valid; u8 mode; u64 stamp; u16 code; };
#define OFF(T,F) __builtin_offsetof(T,F)
#define DESC(T) sizeof(T),alignof(T),OFF(T,tag),OFF(T,count),OFF(T,mode),OFF(T,valid),OFF(T,stamp),OFF(T,code)
#define EXPORT(S) extern "C" __attribute__((used,section(S))) const
EXPORT(".research.layout") u32 layout[] = {sizeof(void*),sizeof(unsigned long),sizeof(Mode),sizeof(bool),DESC(Native),DESC(Fixed),DESC(Reordered)};
EXPORT(".research.native") Native native_record={0x12,0x3456789a,mode_b,true,0x0123456789abcdefULL,0x2468};
EXPORT(".research.fixed") Fixed fixed_record={0x12,0x3456789a,2,1,0x0123456789abcdefULL,0x2468};
EXPORT(".research.reordered") Reordered reordered_record={0x12,0x3456789a,1,2,0x0123456789abcdefULL,0x2468};
// Integer field extraction from a correctly typed object; never run here.
extern "C" __attribute__((noinline,used)) u64 read_stamp(const Native* p) {return p->stamp;}
