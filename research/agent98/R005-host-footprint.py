#!/usr/bin/env python3
"""Original host-only ELF footprint experiment; no target or reference firmware."""
import tempfile, pathlib, subprocess as sp, json, hashlib, os
source='''#include <cstdint>
#ifndef N
#define N 4096
#endif
#ifndef INIT
#define INIT 0
#endif
volatile std::uint8_t payload[N] = {INIT};
int main(int argc, char**) { return payload[static_cast<unsigned>(argc)%N]; }
'''
with tempfile.TemporaryDirectory() as d:
 p=pathlib.Path(d); src=p/'probe.cpp';src.write_text(source)
 rows=[]
 for n in [4096,65536]:
  for init in [0,1]:
   f=p/f'p{n}-{init}.elf'; stripped=f.with_suffix('.stripped'); raw=f.with_suffix('.bin')
   sp.run(['g++','-std=c++23','-Os','-g','-fno-pie','-no-pie',f'-DN={n}',f'-DINIT={init}',str(src),'-o',str(f)],check=True)
   sp.run(['strip','--strip-debug','-o',str(stripped),str(f)],check=True)
   sp.run(['objcopy','-O','binary',str(f),str(raw)],check=True)
   size=sp.check_output(['size',str(f)],text=True).splitlines()[1].split()
   sec=sp.check_output(['readelf','-SW',str(f)],text=True)
   rows.append(dict(n=n,init=init,elf=f.stat().st_size,stripped=stripped.stat().st_size,raw=raw.stat().st_size,text=int(size[0]),data=int(size[1]),bss=int(size[2]),exit=sp.run([str(f)],check=False).returncode,sha256=hashlib.sha256(f.read_bytes()).hexdigest()))
 print(json.dumps(dict(compiler=sp.check_output(['g++','--version'],text=True).splitlines()[0],binutils=sp.check_output(['objcopy','--version'],text=True).splitlines()[0],source_sha256=hashlib.sha256(source.encode()).hexdigest(),rows=rows),indent=2))
