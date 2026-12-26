"""Offline, diagnostic-only queue-drop evidence audit for pinned ESP-IDF.

Never queries the device or qualifies upstream producers. A zero observed
drop count cannot establish complete delivery. No secrets or pointer values
are emitted in the report. The input is local, untrusted historical evidence.
"""
import argparse
import copy
import json
import os
import re
import stat
import tempfile
from pathlib import Path

SDK = "051e4c4eb20346e043cdd47bc388fde75ff8af63"
U32 = (1 << 32) - 1
U64 = (1 << 64) - 1
MAX_DUMP = 65536
MAX_INPUT = 5 * 1024 * 1024
LOOP = re.compile(r"LOOP @(0x[0-9a-fA-F]{1,16}),([^,\r\n]{1,32}) rx:([0-9]{1,10}) dr:([0-9]{1,10})")
HANDLER = re.compile(r"  HANDLER @0x[0-9a-fA-F]{1,16} ev:[^\r\n]{1,256} inv:[0-9]{1,10} time:-?[0-9]{1,20} us")

def require(ok, reason):
    if not ok:
        raise ValueError(reason)

def integer(value, limit):
    return type(value) is int and 0 <= value <= limit

def keys(value, expected):
    return type(value) is dict and set(value) == set(expected)

def parse_dump(raw):
    require(type(raw) is str and 0 < len(raw) <= MAX_DUMP and
            raw.endswith("\n") and raw.isascii(), "empty/oversize/incomplete dump")
    loops = {}
    active = None
    handlers = 0
    no_handlers = False
    for line in raw.split("\n")[:-1]:
        m = LOOP.fullmatch(line)
        if m:
            require(active is None or handlers or no_handlers, "missing handler section")
            address = int(m[1], 16)
            rx, dr = int(m[3]), int(m[4])
            require(address and address not in loops and len(loops) < 32 and
                    rx <= U32 and dr <= U32, "invalid loop identity/counter")
            active = address
            loops[address] = (m[2], rx, dr)
            handlers = 0
            no_handlers = False
        elif line == "  NO HANDLERS REGISTERED":
            require(active is not None and not handlers and not no_handlers, "invalid empty handler section")
            no_handlers = True
        elif HANDLER.fullmatch(line):
            require(active is not None and not no_handlers, "unexpected handler")
            handlers += 1
        else:
            raise ValueError("unexpected dump row")
    require(active is not None and (handlers or no_handlers), "missing final handler section")
    default = [(address, rx, dr) for address, (name, rx, dr) in loops.items() if name == "sys_evt"]
    require(len(default) == 1, "default loop absent/ambiguous")
    return default[0]

def audit(manifest):
    require(keys(manifest, ("schema", "sdk_commit", "boot_tag", "profiling_enabled",
                            "max_window_us", "max_sample_us", "snapshots")), "manifest schema")
    require(manifest["schema"] == "thm.event-drop-observations.v1" and
            manifest["sdk_commit"] == SDK, "schema/SDK mismatch")
    require(integer(manifest["boot_tag"], U64) and manifest["boot_tag"] > 0,
            "invalid boot identity")
    require(manifest["profiling_enabled"] is True, "profiling not attested enabled")
    for key in ("max_window_us", "max_sample_us"):
        require(integer(manifest[key], U64) and manifest[key] > 0, "invalid elapsed budget")
    samples = manifest["snapshots"]
    require(type(samples) is list and 2 <= len(samples) <= 64, "snapshot capacity")
    prior = None
    first = None
    drop_seen = False
    for index, row in enumerate(samples):
        require(keys(row, ("sequence", "boot_tag", "began_us", "ended_us",
                           "complete", "sdk_status", "dump")), "snapshot schema")
        require(integer(row["sequence"], U64) and row["sequence"] == index + 1 and
                integer(row["boot_tag"], U64) and row["boot_tag"] == manifest["boot_tag"],
                "sequence/boot mismatch")
        require(row["complete"] is True and type(row["sdk_status"]) is int and
                row["sdk_status"] == 0, "incomplete/failed dump")
        begin, end = row["began_us"], row["ended_us"]
        require(integer(begin, U64) and integer(end, U64) and begin <= end and
                end - begin <= manifest["max_sample_us"], "invalid sample clock/budget")
        address, rx, dr = parse_dump(row["dump"])
        if prior is not None:
            require(begin >= prior[0], "overlapping/regressed observation")
            require(address == prior[1], "default loop identity changed")
            require(rx >= prior[2] and dr >= prior[3], "counter regression/wrap/reset")
        else:
            first = begin
        require(end - first <= manifest["max_window_us"], "window budget")
        drop_seen = drop_seen or dr != 0
        prior = (end, address, rx, dr)
    return {
        "status": "COUNTED_DROP_OBSERVED" if drop_seen else "NO_COUNTED_DROP_OBSERVED_NOT_QUALIFIED",
        "snapshot_count": len(samples),
        "elapsed_window_us": prior[0] - first,
        "upstream_loss_qualified": False,
        "runtime_admission": False,
        "limitations": [
            "Only default-loop queue-full counters are observed; producer omissions and allocation failures are not counted.",
            "Counter wrap, loop address reuse, record authenticity and continuity cannot be excluded by dump parsing.",
            "Sequential reads are not an atomic queue or dispatch-completion snapshot.",
        ],
    }

def reject_duplicates(pairs):
    result = {}
    for key, value in pairs:
        require(key not in result, "duplicate JSON key")
        result[key] = value
    return result

def read_evidence(path):
    """Bounded regular-file input; do not wait on a FIFO or follow a final link."""
    initial = path.lstat()
    require(stat.S_ISREG(initial.st_mode) and not getattr(initial, 'st_file_attributes', 0) & getattr(stat, 'FILE_ATTRIBUTE_REPARSE_POINT', 0), 'manifest file type')
    flags = os.O_RDONLY | getattr(os, 'O_NONBLOCK', 0) | getattr(os, 'O_NOFOLLOW', 0) | getattr(os, 'O_BINARY', 0)
    fd = os.open(path, flags)
    with os.fdopen(fd, 'rb') as file:
        before = os.fstat(file.fileno())
        require(stat.S_ISREG(before.st_mode) and (before.st_dev, before.st_ino) == (initial.st_dev, initial.st_ino) and 0 < before.st_size <= MAX_INPUT, 'manifest file identity/size')
        raw = file.read(before.st_size + 1)
        after = os.fstat(file.fileno())
        require(len(raw) == before.st_size and (before.st_size, before.st_mtime_ns, before.st_ctime_ns) == (after.st_size, after.st_mtime_ns, after.st_ctime_ns), 'manifest changed during read')
    return raw

def file_selftest():
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        good = root / "good.json"
        good.write_bytes(b"{}")
        require(read_evidence(good) == b"{}", "regular file read")
        (root / "empty").touch()
        (root / "oversize").write_bytes(b"x" * (MAX_INPUT + 1))
        invalid = [root / "empty", root / "oversize", root]
        try:
            (root / "link").symlink_to(good)
        except (OSError, NotImplementedError):
            if os.name == "posix":
                raise
        else:
            invalid.append(root / "link")
        if hasattr(os, "mkfifo"):
            os.mkfifo(root / "fifo")
            invalid.append(root / "fifo")
        for candidate in invalid:
            try:
                read_evidence(candidate)
            except (OSError, ValueError):
                pass
            else:
                raise ValueError("nonregular or invalid file accepted")
        return {"file_positive_cases": 1, "file_negative_cases_rejected": len(invalid)}

def selftest():
    def dump(rx, dr=0, address="0x1234"):
        return (f"LOOP @{address},sys_evt rx:{rx} dr:{dr}\n"
                "  HANDLER @0x4567 ev:WIFI_EVENT,1 inv:1 time:12 us\n"
                "LOOP @0x1235,none rx:0 dr:0\n  NO HANDLERS REGISTERED\n")
    def fixture():
        return {"schema":"thm.event-drop-observations.v1","sdk_commit":SDK,
                "boot_tag":7,"profiling_enabled":True,"max_window_us":20,"max_sample_us":5,
                "snapshots":[{"sequence":i+1,"boot_tag":7,"began_us":10*i,
                              "ended_us":10*i+5,"complete":True,"sdk_status":0,
                              "dump":dump(10+i)} for i in range(2)]}
    positives = 0
    for mode in range(4):
        f = fixture()
        if mode == 1: f["snapshots"][1]["dump"] = dump(11,1)
        if mode == 2:
            f["snapshots"][0]["dump"] = dump(10,2)
            f["snapshots"][1]["dump"] = dump(11,2)
        if mode == 3: f["snapshots"][1]["dump"] = dump(U32)
        result = audit(f)
        require(result["status"] == ("COUNTED_DROP_OBSERVED" if mode in (1,2) else
                                     "NO_COUNTED_DROP_OBSERVED_NOT_QUALIFIED") and
                result["upstream_loss_qualified"] is False and result["runtime_admission"] is False,
                "positive disposition")
        positives += 1
    mutations = (
        lambda f:f.update(profiling_enabled=False),
        lambda f:f.update(sdk_commit="wrong"),
        lambda f:f.update(boot_tag=True),
        lambda f:f.update(max_window_us=0),
        lambda f:f.update(max_sample_us=4),
        lambda f:f.update(max_window_us=14),
        lambda f:f.update(snapshots=f["snapshots"][:1]),
        lambda f:f["snapshots"][1].update(sequence=3),
        lambda f:f["snapshots"][1].update(boot_tag=8),
        lambda f:f["snapshots"][1].update(complete=False),
        lambda f:f["snapshots"][1].update(sdk_status=1),
        lambda f:f["snapshots"][1].update(sdk_status=False),
        lambda f:f["snapshots"][1].update(began_us=4),
        lambda f:f["snapshots"][1].update(ended_us=9),
        lambda f:f["snapshots"][1].update(dump=""),
        lambda f:f["snapshots"][1].update(dump=dump(11).rstrip("\n")),
        lambda f:f["snapshots"][1].update(dump=dump(11,0,"0x9876")),
        lambda f:f["snapshots"][1].update(dump=dump(9)),
        lambda f:f["snapshots"][1].update(dump=dump(U32+1)),
        lambda f:f["snapshots"][1].update(dump=dump(11).replace("sys_evt","other")),
        lambda f:f["snapshots"][1].update(dump=dump(11).replace(",none ",",sys_evt ")),
        lambda f:f["snapshots"][1].update(dump=dump(11).replace("0x1235","0x1234")),
        lambda f:f["snapshots"][1].update(dump=dump(11).replace("  NO HANDLERS REGISTERED\n","")),
        lambda f:f["snapshots"][1].update(dump=dump(11)+"unexpected\n"),
        lambda f:f["snapshots"][1].update(dump=dump(11)+"x"*MAX_DUMP),
        lambda f:f["snapshots"][1].update(dump=dump(11).replace("  HANDLER","  NO HANDLERS REGISTERED\n  HANDLER")),
        lambda f:f["snapshots"][0].update(dump=dump(10,1)),
        lambda f:f.update(runtime_admission=True),
    )
    rejected = 0
    for mutate in mutations:
        f = copy.deepcopy(fixture())
        mutate(f)
        try:
            audit(f)
        except ValueError:
            rejected += 1
        else:
            raise ValueError("negative fixture accepted: "+str(rejected))
    try:
        json.loads('{"x":1,"x":2}', object_pairs_hook=reject_duplicates)
    except ValueError:
        rejected += 1
    else:
        raise ValueError("duplicate JSON accepted")
    return {**file_selftest(),"positive_cases":positives,"negative_cases_rejected":rejected,
            "runtime_admission":False,"upstream_loss_qualified":False}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--selftest", action="store_true")
    group.add_argument("--audit", type=Path)
    args = parser.parse_args()
    if args.selftest:
        print("THERMION_EVENT_LOSS_AUDIT_SELFTEST "+json.dumps(selftest(), sort_keys=True))
        return 0
    try:
        raw = read_evidence(args.audit)
        result = audit(json.loads(raw, object_pairs_hook=reject_duplicates))
    except (OSError, ValueError, RecursionError) as exc:
        # Do not echo untrusted content, local paths or pointer values.
        print(json.dumps({"status":"INVALID_EVIDENCE","runtime_admission":False,
                          "upstream_loss_qualified":False,"error_type":type(exc).__name__}))
        return 2
    print(json.dumps(result, sort_keys=True))
    # Nonzero if positive evidence of a counted queue drop.
    return 1 if result["status"] == "COUNTED_DROP_OBSERVED" else 0

if __name__ == "__main__":
    raise SystemExit(main())
