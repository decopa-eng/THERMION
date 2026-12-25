"""Audit actual host compilation against the admitted host profile.

No claim about runtime effects, link symbols, target build or C++ transitive
includes beyond the compiler search path. Test fixtures are not product modules.
"""
import copy
import json
import pathlib
import shlex
import sys

ROOT = pathlib.Path(__file__).resolve().parent
GRAPH = json.loads((ROOT.parent.parent / "spec/MODULE-GRAPH.json").read_text())
MODULES = {x["id"]: x for x in GRAPH["modules"]}
ENABLED = set(GRAPH["profiles"]["host_mock"]["enabled"])


def require(ok, message):
    if not ok:
        raise ValueError(message)


def audit(entries):
    require(not GRAPH["profiles"]["host_mock"]["hardware_outputs"], "host profile enables outputs")
    require(not any(MODULES[m].get("physical_only") for m in ENABLED), "physical module selected")
    seen = set()
    built = set()
    for entry in entries:
        cwd = pathlib.Path(entry["directory"])
        path = (cwd / entry["file"]).resolve().relative_to(ROOT)
        require(path not in seen, "duplicate translation unit")
        seen.add(path)
        args = entry.get("arguments") or shlex.split(entry["command"])
        require("-std=gnu++23" in args, "wrong language mode")
        includes = set()
        i = 0
        while i < len(args):
            arg = args[i]
            if arg == "-I":
                i += 1
                require(i < len(args), "missing include path")
                inc = args[i]
            elif arg.startswith("-I"):
                inc = arg[2:]
            else:
                require(not arg.startswith(("-isystem", "-iquote", "-idirafter", "-include", "-imacros", "@")),
                        "unreviewed search/forced include option")
                i += 1
                continue
            rel = (cwd / inc).resolve().relative_to(ROOT)
            require(len(rel.parts) == 3 and rel.parts[0] == "components" and rel.parts[2] == "include",
                    "unexpected include root")
            mod = rel.parts[1]
            require(mod in ENABLED, "non-host include module")
            includes.add(mod)
            i += 1
        if path.parts[0] == "components":
            module = path.parts[1]
            require(module in ENABLED, "non-host compilation")
            built.add(module)
            row = MODULES[module]
            allowed = {module, *row["public_deps"], *row["private_deps"]}
            if row.get("composition_root"):
                allowed = ENABLED
            require(includes <= allowed, "undeclared module include dependency")
        else:
            require(path.parts[0] == "tests", "unknown compilation source")
    require(seen == {p.relative_to(ROOT) for p in ROOT.rglob("*.cpp")}, "translation unit inventory mismatch")
    header_only = {"thm_contracts", "thm_platform"}
    require(built | header_only == ENABLED and not built & header_only, "incomplete host component inventory")
    for mod in header_only:
        require(any((ROOT / "components" / mod / "include").rglob("*.hpp")), "missing header-only module")
    return {"translation_units": len(seen), "compiled_component_modules": sorted(built),
            "header_only_modules": sorted(header_only), "complete_host_source_inventory": True,
            "physical_backend_selected": False, "host_profile_modules": len(ENABLED)}


def main():
    entries = json.loads(pathlib.Path(sys.argv[1]).read_text())
    result = audit(entries)
    negatives = []
    for case in range(8):
        bad = copy.deepcopy(entries)
        if case == 0:
            bad.pop()
        elif case == 1:
            bad.append(copy.deepcopy(bad[0]))
        elif case == 2:
            bad[0]["file"] = str(ROOT / "components/thm_actuator_hal/private.cpp")
        elif case == 3:
            bad[0]["command"] += " -I" + str(ROOT / "components/thm_actuator_hal/include")
        elif case == 4:
            bad[0]["command"] = bad[0]["command"].replace("-std=gnu++23", "-std=gnu++20")
        elif case == 5:
            row = next(x for x in bad if "/thm_config/" in x["file"])
            row["command"] += " -I" + str(ROOT / "components/thm_sensor/include")
        elif case == 6:
            bad[0]["command"] += " -include forbidden.hpp"
        else:
            bad[0]["command"] += " -I" + str(ROOT / "../target")
        try:
            audit(bad)
        except ValueError:
            negatives.append(case)
        else:
            raise ValueError(f"negative audit fixture accepted: {case}")
    print("THERMION_HOST_BUILD_AUDIT " + json.dumps({**result, "negative_cases": len(negatives)}, sort_keys=True))


if __name__ == "__main__":
    main()
