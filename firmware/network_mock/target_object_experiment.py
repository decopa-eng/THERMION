"""Isolated ESP32-C3 compile-only network owner experiment.

Never register these owners in target_mock or product profiles. Generate a
disposable SDK project solely to obtain actual compile commands and compile
named relocatable object commands. No app link, image, flash, or execution.
"""
import hashlib
import json
import pathlib
import re
import shlex
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent
CONTRACTS = ROOT / "components/thm_contracts/include"
HOST_CONTRACTS = ROOT.parent / "host/components/thm_contracts/include"
SOURCES = {
    "thm_wifi": ["mock_wifi.cpp"],
    "thm_http": ["mock_http_session.cpp", "mock_http_request.cpp"],
    "thm_mqtt": ["mock_mqtt.cpp"],
    "thm_websocket": ["mock_websocket.cpp"],
    "thm_tls": ["mock_tls_policy.cpp"],
    "thm_auth": ["mock_auth.cpp"],
    "thm_api": ["mock_ingress.cpp"],
}
TYPES = {
    "wifi": ("mock_wifi.hpp", "MockWifi"),
    "http_session": ("mock_http_session.hpp", "MockHttpSession"),
    "http_request": ("mock_http_request.hpp", "MockHttpRequest"),
    "mqtt": ("mock_mqtt.hpp", "MockMqtt"),
    "websocket": ("mock_websocket.hpp", "MockWebSocket"),
    "tls": ("mock_tls_policy.hpp", "MockTlsPolicy"),
    "auth": ("mock_auth.hpp", "MockAuth"),
}
FLAGS = "-std=gnu++23 -Wall -Wextra -Wconversion -Wsign-conversion -Werror -fstack-usage"


def require(ok, message):
    if not ok:
        raise ValueError(message)


def run(*args, cwd=None):
    p = subprocess.run(args, cwd=cwd, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if p.returncode:
        print(p.stdout, flush=True)
        raise ValueError("command failed: " + str(args))
    return p.stdout


def sha(data):
    return hashlib.sha256(data).hexdigest()


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)


def quote(path):
    return '"' + str(path) + '"'


def prepare(work):
    require(not work.exists() and work.parent == pathlib.Path("/work"), "not fresh isolated root")
    write(work / "CMakeLists.txt", 'cmake_minimum_required(VERSION 3.22)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nidf_build_set_property(MINIMAL_BUILD ON)\nproject(thm_network_object_experiment)\nif(NOT IDF_TARGET STREQUAL "esp32c3")\n  message(FATAL_ERROR "C3 only")\nendif()\n')
    write(work / "sdkconfig.defaults", "CONFIG_LIBC_PICOLIBC=y\nCONFIG_COMPILER_OPTIMIZATION_SIZE=y\n")
    write(work / "main/main.cpp", 'extern "C" void app_main() {}\n')
    write(work / "main/CMakeLists.txt", 'idf_component_register(SRCS "main.cpp" PRIV_REQUIRES abi_probe)\n')
    for owner, sources in SOURCES.items():
        base = ROOT / "components" / owner
        path = work / "components" / owner / "CMakeLists.txt"
        includes = [base / "include", CONTRACTS, HOST_CONTRACTS]
        write(path, "idf_component_register(SRCS " + " ".join(quote(base / s) for s in sources) +
              " INCLUDE_DIRS " + " ".join(map(quote, includes)) + ")\n" +
              "target_compile_options(${COMPONENT_LIB} PRIVATE " + FLAGS + ")\n")
    probe = '#include <cstdint>\n' + "".join('#include "thm/' + header + '"\n' for header, _ in TYPES.values())
    probe += '#include "thm/mock_wifi_ingress.hpp"\n'
    probe += '#include "thm/mock_wifi_supervision.hpp"\n'
    probe += 'static_assert(sizeof(void*)==4);\nstatic_assert(sizeof(std::uint64_t)==8);\nextern "C" {\n'
    probe += "".join("unsigned char thm_abi_" + key + "[sizeof(thm::" + name + ")]{};\n" for key, (_, name) in TYPES.items())
    probe += "unsigned char thm_abi_wifi_ingress[sizeof(thm::MockWifiIngress)]{};\n"
    probe += "unsigned char thm_abi_wifi_supervision[sizeof(thm::MockWifiSupervision)]{};\n"
    probe += '}\n'
    write(work / "components/abi_probe/abi_probe.cpp", probe)
    write(work / "components/abi_probe/CMakeLists.txt",
          'idf_component_register(SRCS "abi_probe.cpp" PRIV_REQUIRES ' + " ".join(SOURCES) + ")\n" +
          "target_compile_options(${COMPONENT_LIB} PRIVATE " + FLAGS + ")\n")


def parse_stack(content):
    rows = []
    for line in content.splitlines():
        if not line.strip():
            continue
        f = line.rsplit("\t", 2)
        require(len(f) == 3 and f[0] and f[1].isdecimal() and f[2] in {"static","dynamic","dynamic,bounded"}, "stack format")
        rows.append({"function": f[0], "bytes": int(f[1]), "qualifier": f[2]})
    require(rows, "missing owner stack rows")
    return rows


def validate_elf(output):
    require(re.search(r"Class:\s+ELF32\b", output) and re.search(r"Type:\s+REL\b", output)
            and re.search(r"Machine:\s+RISC-V\b", output), "not ELF32 RISC-V relocatable")


def image_inventory(build):
    return {str(p.relative_to(build)): sha(p.read_bytes())
            for p in sorted(build.rglob("*")) if p.is_file() and p.suffix in {".elf",".bin"}}


def is_configure_probe(path):
    # CMake's compiler ABI detection output only, under its version directory.
    return re.fullmatch(r"CMakeFiles/[0-9][0-9.]*[A-Za-z0-9._-]*/CMakeDetermineCompilerABI_(C|CXX|ASM)\.bin",path) is not None


def probe_selftest():
    require(is_configure_probe("CMakeFiles/3.30.2/CMakeDetermineCompilerABI_CXX.bin"),"expected compiler probe rejected")
    negatives = ["thm_network_object_experiment.elf","bootloader/bootloader.elf",
                 "partition_table/partition-table.bin","CMakeFiles/3.30.2/app.bin",
                 "CMakeFiles/3.30.2/extra/CMakeDetermineCompilerABI_C.bin"]
    require(all(not is_configure_probe(p) for p in negatives),"image classifier negative accepted")
    return len(negatives)


def expand_response(args, cwd, roots, seen=None, depth=0):
    """Expand GCC response-file inputs, not arbitrary shell expressions."""
    require(depth<=4,"response nesting limit")
    seen = {} if seen is None else seen
    result = []
    for arg in args:
        if not arg.startswith("@"):
            result.append(arg)
            continue
        path = (cwd / arg[1:]).resolve()
        require(any(path.is_relative_to(root) for root in roots) and path.is_file(),
                "unreviewed response input: " + str(path))
        require(path not in seen and len(seen)<32 and path.stat().st_size<=262144,
                "response cycle or size limit: " + str(path))
        raw = path.read_bytes()
        seen[path] = sha(raw)
        result.extend(expand_response(shlex.split(raw.decode(),posix=True),cwd,roots,seen,depth+1))
    require(len(result)<=16384,"expanded argument limit")
    return result


def compile_args(args, cwd, build):
    roots = (build.resolve(), pathlib.Path("/opt/esp/idf").resolve(),
             pathlib.Path("/opt/esp/tools").resolve())
    hashes = {}
    expanded = expand_response(args,cwd,roots,hashes)
    # Remove only explicitly recognized temporary-output requests, if any.
    # Their removal does not change optimization or source semantics.
    temp_flags = {"-save-temps","-save-temps=obj","-save-temps=cwd"}
    removed = [a for a in expanded if a in temp_flags]
    result = [a for a in expanded if a not in temp_flags]
    require(result.count("-c")==1 and result.count("-o")==1,"not an object compile")
    forbidden = ("-Wl,","-Xlinker","-fplugin","-wrapper","-save-temps",
                 "-dumpdir","-dumpbase","-aux-info","-fuse-ld","-flto")
    require(not any(a.startswith(forbidden) or a in {"-E","-S","-shared","-r","-M","-MM","-###","--help","--version"} for a in result),
            "forbidden compile option: " + str([a for a in result if a.startswith(forbidden) or a in {"-E","-S","-shared","-r","-M","-MM","-###","--help","--version"}]))
    # GCC dependency output, when present, must remain within the disposable build.
    for i,a in enumerate(result):
        if a in {"-MF","-MJ"}:
            require(i+1<len(result) and (cwd/result[i+1]).resolve().is_relative_to(build),"dependency output outside build")
        elif a.startswith(("-MF","-MJ")):
            require((cwd/a[3:]).resolve().is_relative_to(build),"dependency output outside build")
    return result, {"response_sha256":{str(p):v for p,v in sorted(hashes.items())},
                    "removed_temp_flags":removed,
                    "expanded_command_sha256":sha(json.dumps(result).encode())}


def response_selftest():
    import tempfile
    with tempfile.TemporaryDirectory() as directory:
        root = pathlib.Path(directory).resolve()
        (root/"flags").write_text('-DVALUE=1 -I"some path" @nested')
        (root/"nested").write_text("-Os")
        args = ["cc","@flags","-c","-o","owner.o"]
        actual, metadata = compile_args(args,root,root)
        require(actual==["cc","-DVALUE=1","-Isome path","-Os","-c","-o","owner.o"] and len(metadata["response_sha256"])==2,"response expansion")
        count=0
        for bad in (["cc","@/etc/passwd","-c","-o","x"],["cc","-Wl,foo","-c","-o","x"],
                    ["cc","-E","-c","-o","x"],["cc","-c","-o","x","-MF","../bad.d"],
                    ["cc","-o","x"],["cc","-c","-o","x","-fplugin=x"]):
            try:
                compile_args(bad,root,root)
            except ValueError:
                count+=1
            else:
                raise ValueError("response/compile negative accepted")
        (root/"cycle").write_text("@cycle")
        try:
            compile_args(["cc","@cycle","-c","-o","x"],root,root)
        except ValueError:
            count+=1
        else:
            raise ValueError("response cycle accepted")
        return count


def inspect(work):
    build = work / "build"
    config = (work / "sdkconfig").read_text()
    require("CONFIG_LIBC_PICOLIBC=y" in config and 'CONFIG_IDF_TARGET="esp32c3"' in config, "SDK config mismatch")
    expected = {(ROOT / "components" / owner / src).resolve(): owner for owner, sources in SOURCES.items() for src in sources}
    probe = (work / "components/abi_probe/abi_probe.cpp").resolve()
    expected[probe] = "abi_probe"
    db = json.loads((build / "compile_commands.json").read_text())
    records = {}
    owner_roots = {(ROOT / "components" / owner / "include").resolve(): owner for owner in SOURCES}
    for row in db:
        cwd = pathlib.Path(row["directory"]).resolve()
        path = (cwd / row["file"]).resolve()
        if path not in expected:
            continue
        require(path not in records, "duplicate object source")
        raw_args = row.get("arguments") or shlex.split(row["command"])
        args, replay = compile_args(raw_args,cwd,build)
        replay["generated_command_sha256"] = sha(json.dumps(raw_args).encode())
        owner = expected[path]
        require(any("riscv32-esp-elf-g++" in pathlib.Path(a).name for a in args[:3]), "wrong compiler")
        std = [a for a in args if a.startswith("-std=")]
        opts = [a for a in args if re.fullmatch(r"-O(?:[0-3sgz]|fast)?", a)]
        require(std and std[-1] == "-std=gnu++23" and opts and opts[-1] == "-Os" and "-Werror" in args and "-fstack-usage" in args, "effective flags mismatch")
        include_roots = set()
        i = 0
        while i < len(args):
            a = args[i]
            if a == "-I":
                i += 1
                include_roots.add((cwd / args[i]).resolve())
            elif a.startswith("-I") and len(a)>2:
                include_roots.add((cwd / a[2:]).resolve())
            i += 1
        actual_owners = {owner_roots[p] for p in include_roots if p in owner_roots}
        require(actual_owners == (set(SOURCES) if owner == "abi_probe" else {owner}), "unexpected owner includes: " + owner)
        require(CONTRACTS in include_roots and HOST_CONTRACTS in include_roots, "missing neutral headers")
        require(args.count("-o")==1 and args.count("-c")==1, "not a compile command")
        output = (cwd / args[args.index("-o")+1]).resolve()
        require(output.is_relative_to(build), "object outside build")
        require(sum((cwd / a).resolve()==path for a in args[1:] if not a.startswith("-"))==1,"source operand mismatch")
        records[path] = (owner, output, args, cwd, replay)
    require(set(records)==set(expected), "source inventory mismatch")
    # Configuration may produce compiler-detection binaries. Admit only
    # precisely named CMake ABI probes, not an app, bootloader or partition image.
    before = image_inventory(build)
    require(all(is_configure_probe(p) for p in before),
            "unexpected configure image inventory: " + str(before))
    print("THERMION_NETWORK_CONFIGURE_PROBES " + json.dumps(before,sort_keys=True),flush=True)
    # Execute the actual generated compiler commands directly. No Ninja
    # dependency build, link rule, archive, binary generation or flash target.
    for path, (owner, obj, args, cwd, replay) in records.items():
        require(not obj.exists(), "object exists before replay")
        print("THERMION_NETWORK_REPLAY " + json.dumps({"source":str(path),"metadata":replay},sort_keys=True),flush=True)
        obj.parent.mkdir(parents=True,exist_ok=True)
        output = run(*args,cwd=cwd)
        require("warning:" not in output.lower(), "compile warning: " + str(path))
    after = image_inventory(build)
    require(after == before, "new or changed image inventory: " + str(after))
    print("THERMION_NETWORK_POST_COMPILE_PROBES " + json.dumps(after,sort_keys=True),flush=True)
    data = {}
    objects = {}
    for path, (owner, obj, args, cwd, replay) in records.items():
        require(obj.is_file(), "missing object")
        validate_elf(run("riscv32-esp-elf-readelf", "-h", str(obj)))
        symbols = run("riscv32-esp-elf-nm", "-P", "-S", str(obj))
        if owner == "abi_probe":
            for line in symbols.splitlines():
                f = line.split()
                if f and f[0].startswith("thm_abi_"):
                    require(len(f)==4 and f[1] in {"B","D"}, "ABI symbol format")
                    objects[f[0].removeprefix("thm_abi_")] = int(f[3],16)
            continue
        fields = run("riscv32-esp-elf-size", "-B", str(obj)).splitlines()[-1].split()
        require(len(fields)>=6 and all(x.isdecimal() for x in fields[:4]), "size format")
        text, init, bss, total = map(int, fields[:4])
        require(text+init+bss==total, "size arithmetic")
        su = obj.with_suffix(".su")
        require(su.is_file(), "missing stack file")
        rows = parse_stack(su.read_text().replace(str(ROOT)+"/",""))
        key = str(path.relative_to(ROOT))
        data[key] = {"owner":owner,"text":text,"data":init,"bss":bss,
                     "source_sha256":sha(path.read_bytes()),"command_sha256":sha(json.dumps([str(cwd),args]).encode()),
                     "stack_rows":len(rows),"max_frame":max(rows,key=lambda x:x["bytes"]),
                     "unbounded_dynamic_rows":sum(x["qualifier"]=="dynamic" for x in rows)}
    require(set(objects)==set(TYPES)|{"wifi_ingress","wifi_supervision"} and all(v>0 for v in objects.values()) and len(data)==8, "resource inventory")
    ingress_bytes = objects.pop("wifi_ingress")
    supervision_bytes = objects.pop("wifi_supervision")
    objects["sum"] = sum(objects.values())
    return {"scope":"isolated_relocatable_compile_only_no_link_or_execution","compiler":run("riscv32-esp-elf-g++","--version").splitlines()[0],
            "sdkconfig_sha256":sha(config.encode()),"object_units":len(data),"abi_probe_units":1,"abi_bytes":objects,"wifi_ingress_including_owner_abi_bytes":ingress_bytes,"wifi_supervision_including_ingress_abi_bytes":supervision_bytes,
            "owners":data,"text_sum":sum(x["text"] for x in data.values()),
            "unbounded_dynamic_rows":sum(x["unbounded_dynamic_rows"] for x in data.values()),
            "configure_probe_inventory":before,"post_compile_probe_inventory":after,"image_classifier_negative_cases":probe_selftest(),"response_compile_negative_cases":response_selftest(),"replay_metadata":{str(p):v[4] for p,v in records.items()},"direct_compile_commands":len(records),"linked_image":False,"physical_operation_authorized":False}


def main():
    work = pathlib.Path(sys.argv[1]).resolve()
    response_selftest()
    probe_selftest()
    prepare(work)
    run("idf.py","-B","build","-DIDF_TARGET=esp32c3","reconfigure",cwd=work)
    result = inspect(work)
    print("THERMION_NETWORK_TARGET_OBJECTS " + json.dumps(result,sort_keys=True))


if __name__ == "__main__":
    main()
