#!/usr/bin/env python3
"""Original compile-only continuation of R054 including principal VFS dispatch object. No final link."""
import hashlib,json,pathlib,re,shlex,subprocess
P=pathlib.Path
root=P.cwd()
def call(a,cwd):return subprocess.check_output([str(x) for x in a],cwd=cwd,text=True)
def run(a,cwd):subprocess.run([str(x) for x in a],cwd=cwd,check=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
profiles=[("base",10,"y"),("socket_only",10,"n")]
rows=[]
for mode,count,select in profiles:
    w=root/mode;(w/"main").mkdir(parents=True)
    (w/"CMakeLists.txt").write_text("cmake_minimum_required(VERSION 3.22)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nproject(thm_r055_research)\n")
    (w/"main/CMakeLists.txt").write_text('idf_component_register(SRCS "probe.c" INCLUDE_DIRS "." REQUIRES lwip vfs)\n')
    (w/"main/probe.c").write_text('''#include "sdkconfig.h"
#include <sys/select.h>
#include "esp_vfs.h"
#include "lwip/sockets.h"
unsigned char fd_set_bytes[sizeof(fd_set)];
unsigned char fd_set_size[FD_SETSIZE];
unsigned char max_fds[MAX_FDS];
unsigned char socket_offset[LWIP_SOCKET_OFFSET];
unsigned char socket_count[CONFIG_LWIP_MAX_SOCKETS];
unsigned char vfs_ops_bytes[sizeof(esp_vfs_fs_ops_t)];
_Static_assert(MAX_FDS == FD_SETSIZE,"descriptor capacity");
_Static_assert(LWIP_SOCKET_OFFSET + CONFIG_LWIP_MAX_SOCKETS == FD_SETSIZE,"partition");
_Static_assert(LWIP_SOCKET_OFFSET >= 6,"non-socket reserve");
''')
    defaults={"CONFIG_LIBC_PICOLIBC":"y","CONFIG_COMPILER_OPTIMIZATION_SIZE":"y","CONFIG_VFS_SUPPORT_IO":"y","CONFIG_VFS_SUPPORT_SELECT":select,"CONFIG_LWIP_MAX_SOCKETS":str(count)}
    (w/"sdkconfig.defaults").write_text("".join(f"{k}={v}\n" for k,v in defaults.items()))
    run(["idf.py","-DIDF_TARGET=esp32c3","reconfigure"],w)
    cfg=(w/"sdkconfig").read_text().splitlines()
    for k,v in defaults.items():
        assert (f"{k}={v}" if v!="n" else f"# {k} is not set") in cfg,(mode,k,v)
    entries=json.loads((w/"build/compile_commands.json").read_text())
    def compile_one(suffix,name):
        e,=[e for e in entries if e["file"].endswith(suffix)]
        args=shlex.split(e["command"]);cwd=e["directory"];dest=w/(name+".o")
        args[args.index("-o")+1]=str(dest)
        run(args,cwd)
        hdr=call(["riscv32-esp-elf-readelf","-h",dest],cwd)
        for pat in [r"Class:\s+ELF32",r"Type:\s+REL\b",r"Machine:\s+RISC-V",r"Entry point address:\s+0x0\b",r"Number of program headers:\s+0\b"]:assert re.search(pat,hdr),hdr
        sym=call(["riscv32-esp-elf-readelf","-Ws",dest],cwd)
        sec=call(["riscv32-esp-elf-readelf","-SW",dest],cwd)
        alloc=[]
        for line in sec.splitlines():
            m=re.match(r"^\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+\w+\s+\w+\s+(\w+)\s+\w+\s+([A-Z]+)\s+",line)
            if m and "A" in m[4]:alloc.append(dict(name=m[1],type=m[2],bytes=int(m[3],16),flags=m[4]))
        return dict(sha256=sha(dest),command=e["command"],allocated=alloc,symbols=sym,undefined=call(["riscv32-esp-elf-nm","-u",dest],cwd),header=hdr)
    abi=compile_one("/main/probe.c","abi")
    fields={n:int(s) for s,n in re.findall(r"^\s*\d+:\s+\w+\s+(\d+)\s+OBJECT\s+GLOBAL\s+DEFAULT\s+\d+\s+(\w+)$",abi["symbols"],re.M)}
    assert set(fields)=={"fd_set_bytes","fd_set_size","max_fds","socket_offset","socket_count","vfs_ops_bytes"},fields
    assert fields["socket_count"]==count and fields["socket_offset"]+count==fields["fd_set_size"]==fields["max_fds"]
    abi["fields"]=fields
    lwip=compile_one("/port/esp32xx/vfs_lwip.c","lwip_vfs")
    vfs=compile_one("/components/vfs/vfs.c","vfs")
    calls=compile_one("/components/vfs/vfs_calls.c","vfs_calls")
    for obj in (lwip,vfs,calls):
        obj["selected_symbols"]=[s for s in obj.pop("symbols").splitlines() if re.search(r"\b(?:select|esp_vfs_select|esp_vfs_lwip_sockets_register|s_lwip_select_ops|s_lwip_vfs|close_pending|start_select|s_fd_table)\b",s)]
    assert not (w/"build/thm_r055_research.elf").exists() and not (w/"build/thm_r055_research.bin").exists()
    rows.append(dict(mode=mode,count=count,select=select,config_sha256=sha(w/"sdkconfig"),abi=abi,lwip=lwip,vfs=vfs,calls=calls))
    print("PROFILE_COMPLETE="+mode,flush=True)
print("BEGIN_R055_JSON")
print(json.dumps(rows,separators=(",",":")))
print("END_R055_JSON")
print("R055_COMPILE_ONLY_PASS")
