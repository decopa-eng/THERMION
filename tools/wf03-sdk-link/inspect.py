import hashlib,json,pathlib,re,subprocess,sys
profile,build=sys.argv[1:]
p=pathlib.Path(build)
def digest(q): return hashlib.sha256(pathlib.Path(q).read_bytes()).hexdigest()
def run(*args): return subprocess.check_output(args,text=True)
elf=p/'thm_wf03_probe.elf'
mp=p/'thm_wf03_probe.map'
assert elf.is_file() and mp.is_file()
header=run('riscv32-esp-elf-readelf','-h',str(elf))
assert re.search(r'Class:\s+ELF32',header)
assert re.search(r'Type:\s+EXEC',header)
assert re.search(r'Machine:\s+RISC-V',header)
symbols=run('riscv32-esp-elf-nm',str(elf))
assert re.search(r'\b[Tt] app_main$',symbols,re.M)
assert re.search(r'\b[Tt] wf03_probe$',symbols,re.M)
cmds=json.loads((p/'compile_commands.json').read_text())
probe=[x for x in cmds if x['file'].endswith('/main/probe.cpp')]
assert len(probe)==1
flags=re.findall(r'-std=([^\s"]+)',probe[0]['command'])
assert flags[-1]=='gnu++23',flags
config=pathlib.Path('config_'+profile)
assert f'CONFIG_LIBC_{profile}=y' in config.read_text().splitlines()
size=run('riscv32-esp-elf-size',str(elf))
nums=size.splitlines()[-1].split()
assert len(nums)>=6
# Map evidence records actual retained/archive mentions, without assuming that
# a particular libc symbol is supplied by an archive rather than ROM/wrapper.
maptext=mp.read_text(errors='replace')
providers=[line.strip()[:260] for line in maptext.splitlines() if re.search(r'(libc\.a\(|\bstrtoul\b|\bstrlen\b)',line)]
assert providers
result={'profile':profile,'effective_cpp_standard':flags[-1],
        'probe_sha256':digest('main/probe.cpp'),'sdkconfig_sha256':digest(config),
        'elf_sha256':digest(elf),'map_sha256':digest(mp),'elf_file_bytes':elf.stat().st_size,
        'elf_size_categories':dict(zip(['text','data','bss'],map(int,nums[:3]))),
        'map_provider_examples':providers[:20], 'map_provider_match_count':len(providers),
        'elf_class':'ELF32','elf_type':'EXEC','machine':'RISC-V',
        'target_executed':False,'product_image':False}
(p/'receipt.json').write_text(json.dumps(result,sort_keys=True)+'\n')
print('WF03_LINK_PROFILE '+json.dumps(result,sort_keys=True))
