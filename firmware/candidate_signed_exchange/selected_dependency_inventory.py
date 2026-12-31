"""Offline selected-build source/link-input inventory, not a release SBOM or license opinion."""
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import re

SCOPE = "SELECTED_BUILD_INPUT_INVENTORY_NOT_LINKED_CODE_OR_LICENSE_ACCEPTANCE"
LICENSE_RE = re.compile(r"^(?:LICENSE|COPYING|NOTICE)(?:[0-9]*)(?:$|[._-].*)", re.I)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def evidence(path):
    return {"sha256": digest(path), "bytes": path.stat().st_size}


def normalized(path, roots):
    path = path.resolve(strict=True)
    for label, base in roots:
        if path.is_relative_to(base):
            return label + "/" + path.relative_to(base).as_posix()
    raise ValueError("unclassified build input: " + str(path))


def compile_inventory(commands, roots):
    rows = {}
    seen_commands = set()
    counts = defaultdict(int)
    for command in commands:
        # A source can legitimately be compiled in distinct contexts.
        # Reject only an identical repeated compile-command record.
        identity=json.dumps(command,sort_keys=True,separators=(",",":"))
        if identity in seen_commands:
            raise ValueError("duplicate compile command")
        seen_commands.add(identity)
        path = Path(command["file"])
        if not path.is_absolute():
            path = Path(command["directory"]) / path
        name = normalized(path, roots)
        if name not in rows:
            rows[name] = evidence(path.resolve(strict=True))
        words = name.split("/")
        group = "/".join(words[:3]) if words[:2] == ["sdk", "components"] else words[0]
        counts[group] += 1
    if not rows or not any(k.startswith("sdk/components/") for k in counts):
        raise ValueError("missing SDK compile inputs")
    return rows, dict(counts)


def link_archive_inventory(map_text, build, roots):
    # GNU ld LOAD records identify link inputs, NOT code retained from
    # every archive. Repeated LOAD records may be group rescans.
    if "Linker script and memory map" not in map_text:
        raise ValueError("missing linker memory-map section")
    body = map_text.split("Linker script and memory map", 1)[1]
    rows = {}
    for line in body.splitlines():
        match = re.fullmatch(r"\s*LOAD\s+(.+?\.a)\s*", line)
        if not match:
            continue
        p = Path(match.group(1))
        if not p.is_absolute():
            p = build / p
        name = normalized(p, roots)
        if name not in rows:
            rows[name] = evidence(p.resolve(strict=True))
    if not rows or not any(name.startswith("build/esp-idf/") for name in rows):
        raise ValueError("missing SDK link archive inputs")
    return rows


def license_files(base, label):
    rows = {}
    for p in base.rglob("*"):
        if p.is_file() and LICENSE_RE.fullmatch(p.name):
            # No dereferencing alias outside the component/source tree.
            name = normalized(p, [(label, base)])
            rows[name] = evidence(p.resolve(strict=True))
    return rows


def validate_license_observations(rows, label, sdk_components=()):
    """Validate observed identities, including unrelated/empty files.

    This checks record shape and routing domain, not actual file contents
    or effective license. Only the build can observe the original bytes.
    """
    if label not in ("build_distribution", "toolchain") or not isinstance(rows, dict):
        raise ValueError("invalid observed license inventory")
    for name, identity in rows.items():
        if (not isinstance(name, str) or "\\" in name or any(ord(ch)<32 or ord(ch)==127 for ch in name)
                or any(x in ("", ".", "..") for x in name.split("/"))):
            raise ValueError("invalid observed license path")
        parts=name.split("/")
        if len(parts)<2 or not LICENSE_RE.fullmatch(parts[-1]):
            raise ValueError("invalid observed license basename")
        if label=="toolchain":
            allowed=parts[0]=="toolchain"
        else:
            allowed=(parts[0]=="managed" or parts[0]=="sdk" and
                     (len(parts)==2 or len(parts)>=4 and parts[1]=="components" and parts[2] in sdk_components))
        if not allowed:
            raise ValueError("observed license outside inventory namespace")
        if (not isinstance(identity,dict) or set(identity)!={"bytes","sha256"}
                or type(identity["bytes"]) is not int or identity["bytes"]<0
                or not isinstance(identity["sha256"],str) or not re.fullmatch(r"[0-9a-f]{64}",identity["sha256"])
                or identity["bytes"]==0 and identity["sha256"]!=hashlib.sha256(b"").hexdigest()):
            raise ValueError("invalid observed license file identity")



def build_inventory(build, sdk, project, managed, toolchain, source_commit):
    roots = [("build", build), ("managed", managed), ("sdk", sdk),
             ("first_party", project), ("toolchain", toolchain)]
    commands_path = build / "compile_commands.json"
    map_path = build / "thm_selected_runtime.map"
    commands = json.loads(commands_path.read_text(encoding="utf-8"))
    sources, groups = compile_inventory(commands, roots)
    archives = link_archive_inventory(map_path.read_text(encoding="utf-8"), build, roots)
    licenses = {}
    component_dispositions = {}
    for group in sorted(groups):
        if not group.startswith("sdk/components/"):
            continue
        component = group.split("/")[-1]
        directory = sdk / "components" / component
        found = license_files(directory, group)
        licenses.update(found)
        component_dispositions[component] = {"compile_units": groups[group],
            "component_license_files": len(found),
            "license_review_complete": False}
    sdk_root_licenses = {normalized(p, [("sdk", sdk)]): evidence(p.resolve(strict=True))
        for p in sdk.iterdir() if p.is_file() and LICENSE_RE.fullmatch(p.name)}
    managed_licenses = license_files(managed, "managed")
    if not sdk_root_licenses or not managed_licenses:
        raise ValueError("missing observed SDK or managed license evidence")
    licenses.update(sdk_root_licenses)
    licenses.update(managed_licenses)
    validate_license_observations(licenses,"build_distribution",component_dispositions)
    return {"schema_version": 1, "scope": SCOPE, "source_commit": source_commit,
            "compile_commands_sha256": digest(commands_path),
            "link_map_sha256": digest(map_path), "compile_input_files": sources,
            "compile_groups": groups, "compile_command_count": len(commands),
            "link_archive_inputs": archives,
            "sdk_component_dispositions": component_dispositions,
            "license_file_evidence": licenses,
            "complete_sbom": False, "license_review_complete": False, "linked_code_attribution_complete": False,
            "toolchain_license_review_complete": False, "artifact_uploaded": False,
            "runtime_executed": False, "write_authorized": False, "release_authorized": False}
