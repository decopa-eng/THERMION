#include "R041-fifo.hpp"
// Static objects and externally visible calls; no entrypoint, final link or hardware.
extern "C" { Fixed fixed_queue; Arena<1024> arena1024_queue; Arena<384> arena384_queue; }
#define WRAP(N,Q) extern "C" bool N##_push(const u8* p,u16 n,Stats* s){return Q.push(p,n,*s);} extern "C" u16 N##_pop(u8* p,Stats* s){return Q.pop(p,*s);}
WRAP(fixed,fixed_queue)
WRAP(arena1024,arena1024_queue)
WRAP(arena384,arena384_queue)
