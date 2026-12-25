#!/usr/bin/env bash
set -euo pipefail
git config --global --add safe.directory "$IDF_PATH"
actual="$(git -C "$IDF_PATH" rev-parse HEAD)"
echo "IDF_COMMIT=$actual"
test "$actual" = 051e4c4eb20346e043cdd47bc388fde75ff8af63
idf.py --version
riscv32-esp-elf-g++ --version
for profile in PICOLIBC NEWLIB; do
  b="build_$profile"
  printf "CONFIG_LIBC_%s=y\nCONFIG_COMPILER_OPTIMIZATION_SIZE=y\n" "$profile" > "defaults_$profile"
  idf.py -B "$b" -DIDF_TARGET=esp32c3 -DSDKCONFIG="/project/config_$profile" -DSDKCONFIG_DEFAULTS="/project/defaults_$profile" reconfigure
  grep "^CONFIG_LIBC_$profile=y$" "config_$profile"
  ninja -C "$b" thm_wf03_probe.elf
  python3 inspect.py "$profile" "$b"
done
python3 - <<'PY'
import json
a=json.load(open('build_PICOLIBC/receipt.json'))
b=json.load(open('build_NEWLIB/receipt.json'))
assert a['probe_sha256']==b['probe_sha256']
assert a['effective_cpp_standard']==b['effective_cpp_standard']=='gnu++23'
assert a['elf_sha256']!=b['elf_sha256']
print('WF03_LINK_PAIR '+json.dumps({'picolibc':a,'newlib':b,'scope':'SDK-only ELF link; no application behavior, product resource claim or target execution'},sort_keys=True))
PY

python3 details.py
