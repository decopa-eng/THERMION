"""Bounded mock owner classification and transitive project-input audit.

No claim about direct include edges, SDK dependencies, runtime authority,
or isolation between future product modules inside a fixture group.
"""
import hashlib
import json
from pathlib import Path, PurePosixPath
import sys

FIXTURE_GROUPS = {
    "printer_mock": "fixture:printer",
    "update_mock": "fixture:update",
    "web_ui": "fixture:web",
    "extended_mock": "fixture:retention",
}
NETWORK = {"thm_wifi", "thm_tls", "thm_http", "thm_mqtt", "thm_websocket", "thm_auth", "thm_api"}


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def owner(path, modules):
    p = PurePosixPath(path)
    parts = p.parts
    require(not p.is_absolute() and str(p) == path and ".." not in parts and
            p.suffix in (".cpp", ".hpp"), "unclassified project path: " + path)
    if len(parts) >= 4 and parts[0] in ("host", "network_mock", "target_mock") and parts[1] == "components":
        require(parts[2] in modules, "unknown component owner: " + path)
        return parts[2]
    if len(parts) >= 3 and parts[:2] == ("target_mock", "main"):
        return "fixture:composition"
    if len(parts) >= 2 and parts[0] in FIXTURE_GROUPS:
        return FIXTURE_GROUPS[parts[0]]
    raise ValueError("unclassified project path: " + path)


def audit(records, graph, *, extended):
    require(graph["schema_version"] == 1 and graph["edge_direction"] == "consumer_to_provider",
            "architecture graph format")
    modules = {m["id"]: m for m in graph["modules"]}
    require(len(modules) == len(graph["modules"]), "duplicate architecture owner")
    policy = graph["policy"]
    physical = policy["physical_provider"]
    app = policy["sole_composition_root"]
    require(physical == "thm_actuator_hal" and app == "thm_app" and
            physical in modules and app in modules, "architecture authority identity")
    profile = graph["profiles"]["target_mock"]
    enabled = set(profile["enabled"])
    require(profile["hardware_outputs"] is False and physical not in enabled and
            profile["entry"] == app and enabled | NETWORK <= set(modules),
            "non-actuating profile identity")
    admitted = enabled | NETWORK
    require(app in enabled, "composition root not enabled")
    closures = {}
    def closure(name, visiting):
        require(name in admitted and name != physical, "unadmitted dependency owner: " + name)
        require(name not in visiting, "architecture dependency cycle: " + name)
        if name not in closures:
            result = {name}
            node = modules[name]
            deps = (node["public_deps"] + node["private_deps"] +
                    node.get("profile_private_deps", {}).get("target_mock", []))
            require(name == app or app not in deps, "dependency on composition root: " + name)
            for dep in deps:
                result.update(closure(dep, visiting | {name}))
            closures[name] = result
        return closures[name]
    for name in sorted(admitted):
        closure(name, set())
    fixtures = {
        "fixture:composition": admitted | {"fixture:composition", "fixture:web"},
        "fixture:web": {"fixture:web"},
    }
    if extended:
        fixtures.update({
            "fixture:retention": {"fixture:retention", "fixture:printer", "fixture:update"},
            "fixture:printer": {"fixture:printer"},
            "fixture:update": {"fixture:update"},
        })
    classified = {}
    edges = set()
    for source, inputs in sorted(records.items()):
        consumer = owner(source, modules)
        require(source.endswith(".cpp") and source in inputs and
                inputs == sorted(set(inputs)), "architecture input inventory: " + source)
        if consumer in modules:
            require(consumer in admitted, "unadmitted module owner: " + consumer)
            allowed = admitted if consumer == app else closures[consumer]
        else:
            require(consumer in fixtures, "unadmitted fixture owner: " + consumer)
            allowed = fixtures[consumer]
        for path in inputs:
            provider = owner(path, modules)
            require(provider != physical and provider in allowed,
                    "unapproved transitive project input: " + source + " -> " + path)
            if provider != consumer:
                edges.add((consumer, provider))
        classified[source] = consumer
    return {"units": len(classified), "module_units": sum(x in modules for x in classified.values()),
            "fixture_units": sum(x not in modules for x in classified.values()),
            "owners_by_source": classified, "transitive_owner_pairs": [list(p) for p in sorted(edges)],
            "physical_provider_paths": 0}


def main(graph_path, reference_path):
    raw = Path(graph_path).read_bytes()
    graph = json.loads(raw)
    reference = json.loads(Path(reference_path).read_text())
    require(reference["scope"] == "BOUNDED_MOCK_RECORDED_PROJECT_INPUT_REFERENCE_ONLY",
            "architecture reference scope")
    base = audit(reference["baseline"], graph, extended=False)
    full = audit(reference["full"], graph, extended=True)
    require(base["units"] == 41 and full["units"] == 57 and
            base["module_units"] == full["module_units"] == 24 and
            base["fixture_units"] == 17 and full["fixture_units"] == 33,
            "architecture classification inventory")
    print("THERMION_MOCK_ARCHITECTURE_AUDIT " + json.dumps({
        "scope": "REFERENCE_TRANSITIVE_PROJECT_OWNER_AUDIT_ONLY",
        "graph_sha256": hashlib.sha256(raw).hexdigest(),
        "graph_revision": graph["revision"], "reference_commit": reference["tested_commit"],
        "baseline": base, "full": full, "direct_module_edges_verified": False,
        "sdk_graph_verified": False, "product_isolation_verified": False,
        "physical_operation_authorized": False}, sort_keys=True))


if __name__ == "__main__":
    main(*sys.argv[1:])
