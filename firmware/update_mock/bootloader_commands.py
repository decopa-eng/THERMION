"""Measure compiler-visible bootloader path mapping without changing SDK inputs."""
import json
from pathlib import Path
import shlex
from mock_partition_budget import digest, require


def inspect_commands(rows, root):
    require(root in ("/work", "/work-alt"), "bootloader command root")
    require(type(rows) is list and bool(rows), "bootloader command inventory")
    expected = "-fdebug-prefix-map="+root+"=/thm-source"
    counts = dict(matched=0, missing=0, duplicate=0, conflicting=0)
    normalized, seen, exceptions = [], set(), []
    boot_root = root+"/target_mock/build/bootloader"
    def normalize(value):
        # Only replace this experiment's disposable root, not arbitrary SDK paths.
        return value.replace(root+"/", "/thm-work/").replace(root+"=", "/thm-work=")
    for row in rows:
        directory, source = row["directory"], row["file"]
        require(type(directory) is str and type(source) is str and bool(source)
                and (directory == boot_root or directory.startswith(boot_root+"/"))
                and (str(Path(directory).resolve()) == boot_root or
                     str(Path(directory).resolve()).startswith(boot_root+"/")),
                "bootloader command location")
        args = row.get("arguments") or shlex.split(row["command"])
        require(type(args) is list and bool(args) and all(type(x) is str for x in args),
                "bootloader command arguments")
        positions = [i for i,x in enumerate(args) if x == "-o"]
        require(len(positions)==1 and positions[0]+1<len(args), "bootloader object option")
        obj = str((Path(directory)/args[positions[0]+1]).resolve())
        require(obj.startswith(boot_root+"/") and obj not in seen,
                "bootloader object identity")
        seen.add(obj)
        flags = [x for x in args if x.startswith("-fdebug-prefix-map=")]
        category = ("matched" if flags == [expected] else "missing" if not flags else
                    "duplicate" if len(flags)>1 and all(x==expected for x in flags) else "conflicting")
        counts[category] += 1
        if category != "matched":
            exceptions.append({"category": category, "source": normalize(source),
                               "object": obj[len(boot_root)+1:]})
        normalized.append([normalize(directory), normalize(source), [normalize(x) for x in args]])
    canonical = lambda value: json.dumps(value, sort_keys=True, separators=(",", ":")).encode()
    return {"scope":"BOOTLOADER_COMPILE_DATABASE_OBSERVATION", "root":root,
            "total":len(rows), **counts, "all_commands_mapped":counts["matched"]==len(rows),
            "raw_sha256":digest(canonical(rows)), "normalized_sha256":digest(canonical(normalized)),
            "exceptions":sorted(exceptions, key=lambda row: row["object"]),
            "actual_execution_attested":False}
