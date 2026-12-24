#pragma once
// Original single-threaded FIFO research fixture; not a product queue or network stack.
using u8=unsigned char; using u16=unsigned short; using u32=unsigned int;
static_assert(sizeof(u16)==2 && sizeof(u32)==4);
struct Stats {u32 calls=0, bytes=0;};
inline void copy_bytes(u8* dst,const u8* src,u32 n,Stats& s){if(n){__builtin_memcpy(dst,src,n);++s.calls;s.bytes+=n;}}
struct Fixed {
 static constexpr u32 capacity=1024;
 u8 data[4][256]{}; u16 lens[4]{}; u16 head=0,count=0;
 bool push(const u8* src,u16 n,Stats& s){if(!n||n>256||count==4)return false;u32 i=(head+count)%4;copy_bytes(data[i],src,n,s);lens[i]=n;++count;return true;}
 u16 pop(u8* dst,Stats& s){if(!count)return 0;u16 n=lens[head];copy_bytes(dst,data[head],n,s);head=(head+1)%4;--count;return n;}
};
template<u16 N> struct Arena {
 static constexpr u32 capacity=N;
 u8 data[N]{};u16 lens[4]{};u16 head=0,count=0,read=0,write=0,used=0;
 bool push(const u8* src,u16 n,Stats& s){if(!n||n>256||count==4||n>N-used)return false;u32 first=n<N-write?n:N-write;copy_bytes(data+write,src,first,s);copy_bytes(data,src+first,n-first,s);write=(write+n)%N;used+=n;lens[(head+count)%4]=n;++count;return true;}
 u16 pop(u8* dst,Stats& s){if(!count)return 0;u16 n=lens[head];u32 first=n<N-read?n:N-read;copy_bytes(dst,data+read,first,s);copy_bytes(dst+first,data,n-first,s);read=(read+n)%N;used-=n;head=(head+1)%4;--count;return n;}
};
