#!/usr/bin/env python3
"""Stage 127: compare archived Panda Breath 1.x OTA markers with 04.00.00.02."""
import argparse,hashlib
from pathlib import Path
FW=Path("Firmware")
OLD={
 "1.0.1":FW/"1.0.1/panda_breath_v1.0.1.bin",
 "1.0.2":FW/"1.0.2/panda_breath_v1.0.2.bin",
 "1.0.3":FW/"1.0.3/panda_breath_v1.0.3.bin",
 "1.0.4":FW/"1.0.4/panda_breath_v1.0.4.bin",
 "1.0.5":FW/"1.0.5/panda_breath_v1.0.5.bin",
}
NEW=FW/"04.00.00.02/panda_breath_04.00.00.02.bin"
NEW_ONLY=(b"ota_device_status\0",b"ota_status_seq\0",b"ota_journal\0",b"ota_journal_v2\0",b"ota_upgrade\0")
LEGACY=(b"/ota\0",b"ota_fw\0",b"ota_img\0",b"ota_get_img\0")
PUSHALL=(b"sequence_id",b"pushall")
def main():
 ap=argparse.ArgumentParser();ap.add_argument("firmware_root",type=Path);a=ap.parse_args()
 images={v:(a.firmware_root/p).read_bytes() for v,p in OLD.items()}
 current=(a.firmware_root/NEW).read_bytes()
 # The older OTA route and image-fetch marker family is present in every archived 1.x image.
 for ver,b in images.items():
  missing=[x.decode("ascii") for x in LEGACY if x not in b]
  assert not missing,(ver,"missing legacy markers",missing)
 # The 1.x archives have the generic pushall sequence_id string, not the new OTA sequence key.
 for ver,b in images.items():
  assert all(x in b for x in PUSHALL),(ver,"pushall sequence markers missing")
  missing=[x.decode("ascii") for x in NEW_ONLY if x in b]
  assert not missing,(ver,"unexpected 04.x OTA marker(s)",missing)
 # The 04.00.00.02 image carries the new journal/event family and keeps generic pushall.
 assert all(x in current for x in NEW_ONLY)
 assert all(x in current for x in PUSHALL)
 # The previous /ota + ota_fw family is absent as exact NUL-terminated strings in this image.
 assert all(x not in current for x in LEGACY)
 print("PASS 5/5 archived 1.x images contain the legacy /ota image-fetch marker family")
 print("PASS 5/5 archived 1.x images contain generic pushall sequence_id markers")
 print("PASS 5/5 archived 1.x images lack 04.x ota_device_status/journal/sequence markers")
 print("PASS 1/1 04.00.00.02 image contains the new OTA journal and event marker family")
 print("PASS 1/1 04.00.00.02 image retains generic pushall sequence_id markers")
 print("PASS 1/1 04.00.00.02 image lacks the archived 1.x /ota image-fetch marker family")
 print("LIMIT: exact string deltas do not prove full protocol behavior or intermediate unarchived firmware history")
 for ver,b in images.items():print(f"INFO {ver} bytes={len(b)} sha256={hashlib.sha256(b).hexdigest()}")
 print(f"INFO 04.00.00.02 bytes={len(current)} sha256={hashlib.sha256(current).hexdigest()}")
if __name__=="__main__":main()
