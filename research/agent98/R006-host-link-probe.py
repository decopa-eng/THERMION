#!/usr/bin/env python3
"""Original host-only link reachability probe; no SDK or hardware."""
import tempfile, pathlib, subprocess as sp, json, hashlib
sources={
'main.cpp': '#include <cstdio>\nextern int transform(int);\nint main(int argc,char**) { std::printf("value=%d\\n",transform(argc)); }\n',
'core.cpp': '#include <cstdint>\nextern int helper(int);\nint transform(int x) { return helper(x)+3; }\nextern "C" __attribute__((used,noinline)) int unused_core(int x) { static volatile std::uint8_t bytes[8192]={1}; return bytes[static_cast<unsigned>(x)%8192]; }\n',
'helper.cpp': 'int helper(int x) { return x*7; }\n',
'plugin.cpp': '#include <cstdio>\n#include <cstdint>\nstruct Startup { Startup(){std::puts("registered");} };\nstatic Startup startup;\nextern "C" __attribute__((used,noinline)) int unused_plugin(int x) { static volatile std::uint8_t bytes[16384]={1}; return bytes[static_cast<unsigned>(x)%16384]; }\n'}
profiles=[('plain',False,False,False,False),('sections',True,False,False,False),('gc',True,True,False,False),('whole',True,False,False,True),('whole_gc',True,True,False,True),('lto_gc',True,True,True,False),('lto_whole_gc',True,True,True,True)]
def call(args,cwd): return sp.check_output(args,cwd=cwd,text=True,stderr=sp.STDOUT)
with tempfile.TemporaryDirectory(prefix='a98-r006-') as work:
 root=pathlib.Path(work)
 for name,src in sources.items(): (root/name).write_text(src)
 results=[]
 for name,sections,gc,lto,whole in profiles:
  p=root/name;p.mkdir(); flags=['-std=c++23','-Os','-fno-pie','-fno-exceptions','-fno-rtti']
  if sections: flags+=['-ffunction-sections','-fdata-sections']
  if lto: flags+=['-flto']
  for src in sources: call(['g++',*flags,'-c',str(root/src),'-o',str(p/(src+'.o'))],p)
  call(['gcc-ar','rcs','libparts.a','core.cpp.o','helper.cpp.o','plugin.cpp.o'],p)
  link=['g++',*flags,'-no-pie','main.cpp.o','-Wl,-Map=probe.map']
  if gc: link+=['-Wl,--gc-sections']
  link+=['-Wl,--whole-archive','libparts.a','-Wl,--no-whole-archive'] if whole else ['libparts.a']
  call(link+['-o','probe'],p)
  out=call(['./probe'],p).strip().splitlines(); assert out==(['registered','value=10'] if whole else ['value=10']),out
  nums=call(['size','probe'],p).splitlines()[1].split(); nm=call(['nm','-a','probe'],p)
  results.append(dict(profile=name,sections=sections,gc=gc,lto=lto,whole_archive=whole,text=int(nums[0]),data=int(nums[1]),bss=int(nums[2]),elf=(p/'probe').stat().st_size,archive=(p/'libparts.a').stat().st_size,output=out,unused_core=any(line.endswith(' unused_core') for line in nm.splitlines()),unused_plugin=any(line.endswith(' unused_plugin') for line in nm.splitlines()),helper_symbol=any(line.endswith(' _Z6helperi') for line in nm.splitlines()),elf_sha256=hashlib.sha256((p/'probe').read_bytes()).hexdigest()))
 assert results[0]['unused_core'] and not results[2]['unused_core']
 assert results[3]['unused_plugin'] and not results[4]['unused_plugin']
 print(json.dumps(dict(compiler=call(['g++','--version'],root).splitlines()[0],linker=call(['ld','--version'],root).splitlines()[0],target=call(['g++','-dumpmachine'],root).strip(),source_hashes={n:hashlib.sha256(s.encode()).hexdigest() for n,s in sources.items()},results=results),indent=2))
