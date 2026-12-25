#!/usr/bin/env bash
set -euo pipefail
git config --global --add safe.directory "$IDF_PATH"
test "$(git -C "$IDF_PATH" rev-parse HEAD)" = 051e4c4eb20346e043cdd47bc388fde75ff8af63
# Fixed build policy for the original isolated fixture only. No product configuration.
export SOURCE_DATE_EPOCH=1798156800 TZ=UTC LC_ALL=C.UTF-8
mkdir -p /project/evidence
for profile in PICOLIBC NEWLIB; do
  printf "CONFIG_LIBC_%s=y\nCONFIG_COMPILER_OPTIMIZATION_SIZE=y\nCONFIG_APP_REPRODUCIBLE_BUILD=y\n" "$profile" > /project/repro_defaults
  for attempt in 1 2; do
    # Fixed paths, fresh generated config and full rebuild for each attempt.
    rm -rf /project/repro_build
    rm -f /project/repro_config /project/repro_config.old
    idf.py -B /project/repro_build -DIDF_TARGET=esp32c3 -DSDKCONFIG=/project/repro_config -DSDKCONFIG_DEFAULTS=/project/repro_defaults reconfigure
    grep -Fx "CONFIG_APP_REPRODUCIBLE_BUILD=y" /project/repro_config
    grep -Fx "CONFIG_LIBC_$profile=y" /project/repro_config
    if grep -Fxq "CONFIG_APP_COMPILE_TIME_DATE=y" /project/repro_config; then
      echo 'Unexpected compile-time metadata enabled'; exit 1
    fi
    ninja -C /project/repro_build thm_wf03_probe.elf
    dest="/project/evidence/${profile}_$attempt"
    mkdir -p "$dest"
    cp /project/repro_config "$dest/sdkconfig"
    sha256sum /project/repro_build/thm_wf03_probe.elf | cut -d " " -f 1 > "$dest/linked-elf.sha256"
    cp /project/repro_build/thm_wf03_probe.elf "$dest/app.elf"
    test "$(sha256sum "$dest/app.elf" | cut -d " " -f 1)" = "$(cat "$dest/linked-elf.sha256")"
    cp /project/repro_build/thm_wf03_probe.map "$dest/app.map"
    riscv32-esp-elf-size "$dest/app.elf" > "$dest/size.txt"
    # No object-copy rewrite: Python reads the original verified ELF copy.
  done
done
python3 /project/repro_inspect.py
