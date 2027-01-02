#!/usr/bin/env python3
"""S17: cross-check exact, non-actuating CI witnesses against the original journeys.

This is a regression intake, not an independent/product acceptance evaluator.
Only the CI jobs executing the underlying owners/builds can produce their witnesses.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
PLAN = "spec/POST-REV724-EXECUTION-PLAN.json"
ROADMAP = "spec/PRODUCT-FIRMWARE-ROADMAP.json"
MATRIX = "spec/INTEGRATED-JOURNEYS-REV736.json"

# Concrete regression assertions; each maps a restricted positive outcome and
# failure/refusal to the original journey. No actual-device success is implied.
ROWS = {
    "UJ-01": ("sdk", "Exact asset identity, keyboard/mobile; unavailable schema",
        ["THERMION_BROWSER_STATUS_CASE observed observed PASS",
         "THERMION_BROWSER_STATUS_CASE mobile_navigation readonly PASS",
         "THERMION_BROWSER_STATUS_CASE keyboard_owner_refresh observed PASS",
         "THERMION_BROWSER_STATUS_CASE foreign_schema invalid PASS"]),
    "UJ-02": ("sdk", "Actual owner projections and bounded history; stale/lost/invalid",
        ["THERMION_SDK_SELECTED_STATUS_PROJECTION 3/3",
         "THERMION_BROWSER_STATUS_CASE stale stale PASS",
         "THERMION_BROWSER_STATUS_CASE temperature_zero invalid PASS",
         "THERMION_BROWSER_STATUS_CASE offline_inflight_clear expired PASS",
         "THERMION_BROWSER_STATUS 32/32"]),
    "UJ-03": ("native", "Logical local mock STOP and unavailable controls only",
        ["THERMION_LOCAL_SAFETY_REGRESSION 13/13 PASS",
         "THERMION_HOST_SAFETY_INVENTORY 6/6 PASS",
         "THERMION_MODE_CHAIN_CHECKS 108/108",
         "THERMION_LOCAL_UI_CHECKS 319/319"]),
    "UJ-04": ("sdk", "Actual SDK emulated-NVS owner commit/readback, restart, refusal",
        ["THERMION_BROWSER_PREFERENCE_CASE commit PASS",
         "THERMION_BROWSER_PREFERENCE_CASE restart PASS",
         "THERMION_BROWSER_PREFERENCE_CASE stale PASS",
         "THERMION_BROWSER_PREFERENCE_CASE interrupted_before PASS",
         "THERMION_BROWSER_PREFERENCE_CASE interrupted_after PASS",
         "THERMION_BROWSER_PREFERENCE_CASE lost_notification PASS",
         "THERMION_BROWSER_STATE_TRUTH 6/6 PASS",
         "THERMION_BROWSER_PREFERENCES_COMPATIBILITY 5/5 PASS"]),
    "UJ-05": ("sdk", "Actual isolated setup owner and Chromium fixture; no radio",
        ["THERMION_PRODUCT_WIFI_JOURNEY 25/25 PASS", "THERMION_BROWSER_WIFI 34/34 PASS"]),
    "UJ-06": ("sdk", "Actual internal TLS service, read owner, auth/refusal and retirement",
        ["THERMION_SDK_TLS_RUNTIME 9/9", "THERMION_PRODUCT_API_LOOPBACK 68/68 PASS",
         "THERMION_PRODUCT_API_CASE actual_owner_status_identity PASS",
         "THERMION_PRODUCT_API_CASE no_client_certificate PASS",
         "THERMION_PRODUCT_API_CASE previous_boot_rejected_after_restart PASS",
         "THERMION_PRODUCT_API_CASE mutation_refused PASS",
         "THERMION_SDK_WEB_LOOPBACK 80/80 PASS"]),
    "UJ-07": ("sdk", "Four isolated owner providers; browser unsupported/stale refusal",
        ["THERMION_PRODUCT_PRINTER_PROJECTION 22/22 PASS",
         "THERMION_PRODUCT_PRINTER_JOURNEY 57/57 PASS", "THERMION_BROWSER_PRINTER 70/70 PASS"]),
    "UJ-08": ("sdk", "Actual bounded diagnostic owner/reset and browser loss/pressure",
        ["THERMION_PRODUCT_DIAGNOSTICS_JOURNEY 10/10 PASS",
         "THERMION_DIAGNOSTICS_RESET_HYGIENE 3/3 PASS",
         "THERMION_BROWSER_DIAGNOSTICS 19/19 PASS",
         "THERMION_BROWSER_DIAGNOSTICS_HYGIENE 6/6 PASS"]),
    "UJ-09": ("sdk", "Actual isolated maintenance owner and read-only browser refusal",
        ["THERMION_PRODUCT_MAINTENANCE_JOURNEY 17/17 PASS",
         "THERMION_BROWSER_MAINTENANCE 26/26 PASS"]),
    "UJ-10": ("target", "Selected non-actuating ELF/image separation & exact clean comparison",
        ["THERMION_OFFLINE_RECOVERY_PREREQUISITES 4/4 PASS"]),
    "UJ-11": ("target", "Offline archive recovery and partial notice observations; no release",
        ["THERMION_OFFLINE_RECOVERY_PREREQUISITES 4/4 PASS"]),
}


def require(condition, label):
    if not condition:
        raise ValueError(label)


def strict_json(text):
    def pairs(items):
        result = {}
        for key, value in items:
            require(key not in result, "duplicate JSON field: " + key)
            result[key] = value
        return result
    return json.loads(text, object_pairs_hook=pairs, parse_constant=lambda value: require(False, value))


def read(path):
    return strict_json((ROOT / path).read_text())


def digest(path):
    return hashlib.sha256((ROOT / path).read_bytes()).hexdigest()


def expected_matrix():
    roadmap = read(ROADMAP)
    trace = read(PLAN)["trace_register"]
    original = roadmap["user_journeys"]
    by_id = {row["id"]: row for row in trace["journeys"]}
    require([row["id"] for row in original] == list(ROWS), "original journey ID order")
    require(list(by_id) == list(ROWS) and len(trace["journeys"]) == 11, "plan journey coverage")
    result = []
    for row in original:
        key = row["id"]
        plan = by_id[key]
        require(plan["original_criteria"] == row["positive_and_negative_criteria"] and
                plan["required_packets"] == row["required_packets"] and
                plan["status"] == "NOT_ACCEPTED", key + " original criteria")
        lane, scope, markers = ROWS[key]
        result.append({"id": key, "title": row["title"], "criteria": row["positive_and_negative_criteria"],
                       "fixture_boundary": row["fixture_acceptance_boundary"],
                       "product_boundary": row["product_evidence_boundary"], "actual_product": "OPEN",
                       "required_packets": row["required_packets"],
                       "packet_requirement_ids": sorted(r["id"] for r in trace["requirements"]
                           if r["primary_packet"] in row["required_packets"]),
                       "final_evidence_step": plan["final_evidence_step"],
                       "lane": lane, "fixture_scope": scope, "required_markers": markers})
    require(len(trace["workflow"]) == 24, "original workflow count")
    return {"revision": 736, "scope": "NON_ACTUATING_REGRESSION_ONLY",
            "source_inputs": {p: digest(p) for p in (PLAN, ROADMAP, "spec/PROPOSED-COMPOSITION-REV735.json")},
            "journeys": result,
            "workflow_trace": trace["workflow"],
            "actual_qualified_admission": False, "product_acceptance": False,
            "independent_acceptance": False, "physical_operation_authorized": False,
            "release_authorized": False}


def validate_matrix(data):
    require(data == expected_matrix(), "matrix differs from exact plan/criteria/witnesses/scope")


def witness(lines, prefix):
    values = [strict_json(line[len(prefix):]) for line in lines if line.startswith(prefix)]
    require(len(values) == 1 and isinstance(values[0], dict), "absent/ambiguous " + prefix)
    return values[0]


def fields(row, **expected):
    for key, value in expected.items():
        require(key in row and type(row[key]) is type(value) and row[key] == value,
                "wrong witness field " + key)


def validate_lane(matrix, lane, lines, source, *, asset_sha=None):
    require(re.fullmatch("[a-f0-9]{40}", source), "source identity")
    selected = [row for row in matrix["journeys"] if row["lane"] == lane]
    require(bool(selected), "unknown lane")
    for row in selected:
        for marker in row["required_markers"]:
            require(lines.count(marker) == 1, row["id"] + " missing/ambiguous marker " + marker)
    if lane == "sdk":
        ui = witness(lines, "THERMION_PRODUCT_UI_EVIDENCE ")
        browser = witness(lines, "THERMION_BROWSER_STATUS_EVIDENCE ")
        fields(ui, scope="SDK_LINUX_FIXTURE_ONLY_NO_TARGET_LISTENER", logo_decoded=True,
               favicon_bound=True, keyboard_refresh=True, local_parity=True, history_bound=3,
               raw_sha256=asset_sha or digest("firmware/web_ui/assets/index.html"))
        require(set(ui["owner_states"]) == {"observed", "unavailable", "stale"} and ui["owner_reads"] > 0,
                "actual selected owner states")
        fields(browser, asset_exact=True, asset_sha256=ui["raw_sha256"], cases=32, passed=32,
               runtime_device_executed=False, external_transport_admitted=False, selected_listener_registered=False)
        prefs = witness(lines, "THERMION_PRODUCT_PREFERENCES_EVIDENCE ")
        fields(prefs, scope="SDK_LINUX_EMULATED_NVS_ONLY", cases=20, passed=20,
               fault_history_unchanged=True, operational_intent=False, device_write=False)
        outcomes = prefs["owner_outcomes"]
        require(len(outcomes) == 20 and any(x["state"] == "committed" and x["durable"] is True and
                x["notified"] is False for x in outcomes) and any(x["state"] == "stale_generation" and
                x["durable"] is False for x in outcomes), "actual preference owner outcomes")
        fields(witness(lines, "THERMION_PRODUCT_UI_STATE_TRUTH_EVIDENCE "), cases=6, passed=6,
               owner_writes=0, actual_device_write=False, operational_control=False)
        fields(witness(lines, "THERMION_PRODUCT_WIFI_EVIDENCE "), sdk_cases=25, browser_cases=34,
               radio_activated=False, device_write=False, physical_acceptance=False)
        fields(witness(lines, "THERMION_PRODUCT_PRINTER_EVIDENCE "), sdk_cases=57, browser_cases=70,
               external_peer=False, device_write=False, physical_acceptance=False)
        fields(witness(lines, "THERMION_PRODUCT_DIAGNOSTICS_EVIDENCE "), sdk_cases=13, browser_cases=25,
               cpu_device_measured=False, rf_device_measured=False, installed_flash_observed=False)
        fields(witness(lines, "THERMION_PRODUCT_MAINTENANCE_EVIDENCE "), sdk_cases=17, browser_cases=26,
               device_write=False, installed_image_observed=False, secure_boot_verified=False,
               selected_listener_registered=False)
    elif lane == "target":
        link = witness(lines, "THERMION_SELECTED_RUNTIME_LINK ")
        fields(link, scope="SELECTED_NON_ACTUATING_RUNTIME_LINK_AND_IMAGE_ONLY", runtime_executed=False,
               physical_operation_authorized=False, product_acceptance=False, artifact_uploaded=False)
        package = witness(lines, "THERMION_SELECTED_QUARANTINE_PACKAGE ")
        fields(package, source_commit=source, runtime_executed=False, flash_authorized=False,
               product_acceptance=False, release_authorized=False, artifact_uploaded=False)
        require(package["member_sha256"]["selected-app.bin"] == link["image_sha256"], "image identity")
        repro = witness(lines, "THERMION_SELECTED_CLEAN_REPRODUCIBILITY ")
        fields(repro, source_commit=source, all_outputs_equal=True, runtime_executed=False)
        require(len(repro["byte_identical"]) == 10 and all(v is True for v in repro["byte_identical"].values()),
                "ten exact clean outputs")
        driver = witness(lines, "THERMION_SELECTED_BUILD_DRIVER ")
        fields(driver, source_commit=source, archive_sha256=package["archive_sha256"],
               public_recovery_cli_executed=True, recovered_archive_verified=True,
               cross_build_outputs_equal=True, physical_operation_authorized=False, release_authorized=False)
        notices = witness(lines, "THERMION_SELECTED_OBSERVED_LICENSE_NOTICES ")
        fields(notices, source_commit=source, license_review_complete=False, release_authorized=False)
    return [row["id"] for row in selected]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lane", choices=["sdk", "native", "target"])
    parser.add_argument("--source")
    parser.add_argument("logs", nargs="*", type=Path)
    args = parser.parse_args()
    matrix = read(MATRIX)
    validate_matrix(matrix)
    if args.lane:
        require(args.source == subprocess.check_output(["git", "-C", str(ROOT), "rev-parse", "HEAD"],
                text=True).strip(), "not exact checkout")
        require(bool(args.logs), "logs required")
        lines = [line for path in args.logs for line in path.read_text().splitlines()]
        ids = validate_lane(matrix, args.lane, lines, args.source)
        print("THERMION_INTEGRATED_JOURNEYS " + json.dumps({"source_commit": args.source,
              "matrix_sha256": digest(MATRIX), "lane": args.lane, "journeys": ids,
              "scope": matrix["scope"], "actual_product": "OPEN"}, sort_keys=True))
    else:
        print("THERMION_INTEGRATED_JOURNEY_MATRIX 11/11 OPEN_PRODUCT 24/24 WORKFLOW PASS")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, KeyError, TypeError, OSError) as exc:
        raise SystemExit("S17 REFUSED: " + str(exc)) from exc
